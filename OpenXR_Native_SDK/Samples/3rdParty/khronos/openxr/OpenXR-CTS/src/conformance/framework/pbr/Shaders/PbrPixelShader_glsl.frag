#version 450
precision mediump float;
precision highp int;
// Copyright (c) 2016 - 2017 Mohamad Moneimne and Contributors
// Copyright (C) Microsoft Corporation.  All Rights Reserved
// Copyright 2023-2024, The Khronos Group Inc.
//
// SPDX-License-Identifier: MIT

layout(binding = 0, std140) uniform type_SceneBuffer
{
    mat4 ViewProjection; // offset 0
    vec3 EyePosition; // offset 64
    // implicit 4 bytes of padding
    vec3 LightDirection; // offset 80
    // implicit 4 bytes of padding
    vec3 LightColor; // offset 96
    // implicit 4 bytes of padding
    uint _pad; // explicit 4 bytes of padding so this matches the d3d offsets too
    lowp uint NumSpecularMipLevels; // offset 112
    // implicit 12 bytes of padding
}
SceneBuffer;

layout(binding=1,std140) uniform type_ModelConstantBuffer {
    mat4 ModelToWorld; vec4 Grow; vec4 Digital; highp vec4 Fx; vec4 LampCenter; vec4 LampShape;
} ModelFx;
layout(binding = 2, std140) uniform type_MaterialConstantBuffer
{
    vec4 BaseColorFactor; // offset 0
    float MetallicFactor; // offset 16
    float RoughnessFactor; // offset 20
    vec3 EmissiveFactor; // offset 32
    float _pad; // Need explicit 4 bytes of padding
    float NormalScale; // offset 48
    float OcclusionStrength; // offset 52
    float AlphaCutoff; // offset 56
    // implicit 4 bytes of padding
}
MaterialConstantBuffer;

layout(binding = 4) uniform sampler2D BaseColorSampler;
layout(binding = 5) uniform sampler2D MetallicRoughnessSampler;
layout(binding = 6) uniform sampler2D NormalSampler;
layout(binding = 7) uniform sampler2D OcclusionTextureOcclusionSampler;
layout(binding = 8) uniform sampler2D EmissiveTextureEmissiveSampler;
layout(binding = 9) uniform sampler2D BRDFSampler;
layout(binding = 10) uniform samplerCube SpecularTextureIBLSampler;
layout(binding = 11) uniform samplerCube DiffuseTextureIBLSampler;

// input to fragment shader, output of vertex shader
layout(location = 0) in vec3 varying_POSITION1;
layout(location = 1) in mat3 varying_TANGENT;
layout(location = 4) in vec2 varying_TEXCOORD0;
layout(location = 5) in vec4 varying_COLOR0;
layout(location=6) in float varying_Hi3dAlpha;
layout(location=7) in highp vec3 displayPosition;

layout(location = 0) out vec4 out_var_SV_TARGET;

#define texture2D texture
#define textureCube texture
#define textureCubeLodEXT textureLod

const float M_PI = 3.141592653589793;
const float c_MinRoughness = 0.04;
const vec3 c_f0 = vec3(0.04, 0.04, 0.04);

vec4 SRGBtoLINEAR(vec4 srgbIn)
{
#ifdef MANUAL_SRGB
#ifdef SRGB_FAST_APPROXIMATION
    vec3 linOut = pow(srgbIn.xyz, vec3(2.2));
#else   //SRGB_FAST_APPROXIMATION
    vec3 bLess = step(vec3(0.04045), srgbIn.xyz);
    vec3 linOut = mix(srgbIn.xyz / vec3(12.92), pow((srgbIn.xyz + vec3(0.055)) / vec3(1.055), vec3(2.4)), bLess);
#endif  //SRGB_FAST_APPROXIMATION
    return vec4(linOut, srgbIn.w);
    ;
#else   //MANUAL_SRGB
    return srgbIn;
#endif  //MANUAL_SRGB
}

// Find the normal for this fragment, pulling either from a predefined normal map
// or from the interpolated mesh normal and tangent attributes.
vec3 getNormal()
{
    // Retrieve the tangent space matrix
    mat3 tbn = varying_TANGENT;  // ????

    vec3 n = texture2D(NormalSampler, varying_TEXCOORD0).rgb;
    n = normalize(tbn * ((2.0 * n - 1.0) * vec3(MaterialConstantBuffer.NormalScale, MaterialConstantBuffer.NormalScale, 1.0)));

    return n;
}

// Calculation of the lighting contribution from an optional Image Based Light source.
// Precomputed Environment Maps are required uniform inputs and are computed as outlined in [1].
// See our README.md on Environment Maps [3] for additional discussion.
vec3 getIBLContribution(float perceptualRoughness, float NdotV, vec3 diffuseColor, vec3 specularColor, vec3 n, vec3 reflection)
{
    float lod = (perceptualRoughness * float(SceneBuffer.NumSpecularMipLevels));

    // retrieve a scale and bias to F0. See [1], Figure 3
    vec3 brdf = SRGBtoLINEAR(texture2D(BRDFSampler, vec2(NdotV, 1.0 - perceptualRoughness))).rgb;
    vec3 diffuseLight = SRGBtoLINEAR(textureCube(DiffuseTextureIBLSampler, n)).rgb;

    vec3 specularLight = SRGBtoLINEAR(textureCubeLodEXT(SpecularTextureIBLSampler, reflection, lod)).rgb;

    if (ModelFx.Fx.w > .5) {
        float underwater = step(2.5, ModelFx.Fx.w);
        vec2 lightAxis = normalize(SceneBuffer.LightDirection.xz);
        vec2 crossAxis = vec2(lightAxis.y,-lightAxis.x);
        vec3 normalRoom = vec3(dot(n.xz,crossAxis),n.y,dot(n.xz,lightAxis));
        vec3 reflectedRoom = vec3(dot(reflection.xz,crossAxis),reflection.y,dot(reflection.xz,lightAxis));
        float sky = normalRoom.y*.5+.5;
        vec3 bounce = mix(vec3(.49,.37,.27),vec3(.25,.29,.35),underwater);
        vec3 skylight = mix(vec3(1.12,1.37,1.53),vec3(.93,1.27,1.56),underwater);
        float window = clamp(.44+.56*dot(normalRoom,vec3(.74,.42,-.52)),0.0,1.0);
        diffuseLight += mix(bounce,skylight,sky) + mix(vec3(.36,.40,.42),vec3(.22,.20,.16),underwater)*window;
        float loft = reflectedRoom.y*.5+.5;
        specularLight += mix(.70*bounce,.97*skylight,loft);
        float softKey = dot(reflectedRoom,vec3(-.38,.60,.70));
        float rimStrip = dot(reflectedRoom,vec3(.72,.43,-.54));
        specularLight += mix(vec3(2.60,2.15,1.68),vec3(2.65,2.75,2.86),underwater)*smoothstep(.64-mix(.30,.24,underwater)*perceptualRoughness,.99,softKey);
        specularLight += mix(vec3(.95,1.30,1.55),vec3(.64,1.68,2.05),underwater)*smoothstep(.73-.26*perceptualRoughness,.99,rimStrip);
    }

    vec3 diffuse = diffuseLight * diffuseColor;
    vec3 specular = specularLight * (specularColor * brdf.x + brdf.y);

    // For presentation, this allows us to disable IBL terms
    // diffuse *= u_ScaleIBLAmbient.x;
    // specular *= u_ScaleIBLAmbient.y;

    return diffuse + specular;
}

// Basic Lambertian diffuse
// Implementation from Lambert's Photometria https://archive.org/details/lambertsphotome00lambgoog
// See also [1], Equation 1
vec3 diffuse(vec3 diffuseColor)
{
    return diffuseColor / M_PI;
}

// The following equation models the Fresnel reflectance term of the spec equation (aka F())
// Implementation of fresnel from [4], Equation 15
vec3 specularReflection(vec3 reflectance0, vec3 reflectance90, float VdotH)
{
    return reflectance0 + (reflectance90 - reflectance0) * pow(clamp(1.0 - VdotH, 0.0, 1.0), 5.0);
}

// This calculates the specular geometric attenuation (aka G()),
// where rougher material will reflect less light back to the viewer.
// This implementation is based on [1] Equation 4, and we adopt their modifications to
// alphaRoughness as input as originally proposed in [2].
float geometricOcclusion(float NdotL, float NdotV, float alphaRoughness)
{
    float r = alphaRoughness;

    float attenuationL = 2.0 * NdotL / (NdotL + sqrt(r * r + (1.0 - r * r) * (NdotL * NdotL)));
    float attenuationV = 2.0 * NdotV / (NdotV + sqrt(r * r + (1.0 - r * r) * (NdotV * NdotV)));
    return attenuationL * attenuationV;
}

// The following equation(s) model the distribution of microfacet normals across the area being drawn (aka D())
// Implementation from "Average Irregularity Representation of a Roughened Surface for Ray Reflection" by T. S. Trowbridge, and K. P. Reitz
// Follows the distribution function recommended in the SIGGRAPH 2013 course notes from EPIC Games [1], Equation 3.
highp float microfacetDistribution(highp float NdotH, float alphaRoughness)
{
    highp float roughnessSq = alphaRoughness * alphaRoughness;
    highp float f = (NdotH * roughnessSq - NdotH) * NdotH + 1.0;
    return roughnessSq / (M_PI * f * f);
}

void main()
{
    // Screen-door fade keeps opaque depth ordering stable for the source's large shared batches.
    float noise=fract(52.9829189*fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715))));
    if(varying_Hi3dAlpha<=noise) discard;
    if(varying_POSITION1.y < ModelFx.Grow.x) discard;
    highp float layerH=(varying_POSITION1.y-ModelFx.Grow.x)/max(0.0001,ModelFx.Grow.y-ModelFx.Grow.x);
    if(layerH>ModelFx.Grow.z || layerH>1.02-ModelFx.Grow.w*1.08) discard;
    // Roughness is stored in the 'g' channel, metallic is stored in the 'b' channel.
    // This layout intentionally reserves the 'r' channel for (optional) occlusion map data
    vec4 mrSample = texture(MetallicRoughnessSampler, varying_TEXCOORD0);
    vec4 baseColor = (texture(BaseColorSampler, varying_TEXCOORD0) * varying_COLOR0) * MaterialConstantBuffer.BaseColorFactor;

    // Discard if below alpha cutoff.
    if ((baseColor.w - MaterialConstantBuffer.AlphaCutoff) < 0.0) {
        discard;
    }
    float metallic = clamp(mrSample.z * MaterialConstantBuffer.MetallicFactor, 0.0, 1.0);
    float perceptualRoughness = clamp(mrSample.y * MaterialConstantBuffer.RoughnessFactor, c_MinRoughness, 1.0);

    // Roughness is authored as perceptual roughness; as is convention,
    // convert to material roughness by squaring the perceptual roughness [2].
    float alphaRoughness = perceptualRoughness * perceptualRoughness;
    vec3 diffuseColor = (baseColor.xyz * (vec3(1) - c_f0)) * (1.0 - metallic);
    vec3 specularColor = mix(c_f0, baseColor.xyz, vec3(metallic));

    // Compute reflectance.
    // float _119 = specularColor.x;
    // float _120 = specularColor.y;
    // float _121 = isnan(_120) ? _119 : (isnan(_119) ? _120 : max(_119, _120));
    // float _122 = specularColor.z;
    // float reflectance = isnan(_122) ? _121 : (isnan(_121) ? _122 : max(_121, _122));
    float reflectance = max(max(specularColor.x, specularColor.y), specularColor.z);

    // For typical incident reflectance range (between 4% to 100%) set the grazing reflectance to 100% for typical fresnel effect.
    // For very low reflectance range on highly diffuse objects (below 4%), incrementally reduce grazing reflecance to 0%.
    float reflectance90 = clamp((reflectance)*25.0, 0.0, 1.0);
    vec3 specularEnvironmentR0 = specularColor.xyz;
    vec3 specularEnvironmentR90 = vec3(1.0, 1.0, 1.0) * reflectance90;

    // normal at surface point
    highp vec3 n_orig = (texture(NormalSampler, varying_TEXCOORD0).xyz * 2.0) - vec3(1.0);
    n_orig = gl_FrontFacing ? n_orig : -n_orig;
    vec3 n = normalize(varying_TANGENT * (n_orig * vec3(MaterialConstantBuffer.NormalScale, MaterialConstantBuffer.NormalScale, 1.0)));
    highp vec3 v = normalize(SceneBuffer.EyePosition - varying_POSITION1);
    vec3 l = normalize(SceneBuffer.LightDirection);
    highp vec3 h = normalize(l + v);
    vec3 reflection = -normalize(reflect(v, n));

    float NdotL = clamp(dot(n, l), 0.001, 1.0);
    float NdotV = abs(dot(n, v)) + 0.001;
    float NdotH = clamp(dot(n, h), 0.0, 1.0);
    float LdotH = clamp(dot(l, h), 0.0, 1.0);
    float VdotH = clamp(dot(v, h), 0.0, 1.0);

    // Calculate the shading terms for the microfacet specular shading model
    vec3 F = specularReflection(specularEnvironmentR0, specularEnvironmentR90, VdotH);
    float G = geometricOcclusion(NdotL, NdotV, alphaRoughness);
    highp float D = microfacetDistribution(NdotH, alphaRoughness);

    // Calculation of analytical lighting contribution
    vec3 diffuseContrib = (1.0 - F) * diffuse(diffuseColor);
    highp vec3 specContrib = F * G * D / (4.0 * NdotL * NdotV);

    highp vec3 color = SceneBuffer.LightColor * NdotL * (diffuseContrib + specContrib);

    float grade = ModelFx.Fx.w;
    bool ocean = (grade > 2.5 && grade < 4.5) || grade > 6.5;
    bool stars = (grade > 1.5 && grade < 2.5) || (grade > 5.5 && grade < 6.5);
    bool distant = grade > 3.5;
    vec3 ibl = getIBLContribution(perceptualRoughness, NdotV, diffuseColor, specularColor, n, reflection);
    float ao = texture(OcclusionTextureOcclusionSampler, varying_TEXCOORD0).x;
    float visibility = mix(1.0, ao, MaterialConstantBuffer.OcclusionStrength);
    highp vec3 colorWithIBLandAO = ModelFx.Fx.w > .5 ? color + ibl * visibility : (color + ibl * visibility) * visibility;
    if (ModelFx.Fx.w > .5) {
        if (ocean) {
            vec3 key = vec3(1.98,2.10,2.23);
            vec3 fill = vec3(.051,.085,.108);
            if (!distant) {
                highp vec2 pool = displayPosition.xz + displayPosition.y*vec2(.38,-.25);
                highp float time = ModelFx.Fx.x;
                float fold = .5+.5*sin(dot(pool,vec2(29.0,16.0)) + .95*sin(dot(pool,vec2(-12.0,24.0)) - time*.38) + time*.55);
                float wake = .5+.5*sin(dot(pool,vec2(-19.0,28.0)) - time*.41);
                float ripple = smoothstep(.43,.95,fold*wake)*(.16+.84*max(n.y,0.0));
                float crest = clamp(ModelFx.Fx.z,0.0,1.0);
                key += vec3(.13,.28,.34)*ripple*(1.0+crest*.8);
                fill += vec3(.09,.25,.30)*ripple*(.65+crest*.75);
            }
            colorWithIBLandAO = (color*key+baseColor.rgb*fill*(.60+.40*max(n.y,0.0)))*mix(.58,1.0,visibility) + ibl*visibility;
        } else if (stars) {
            vec3 gold = vec3(2.03,1.88,1.71);
            vec3 fill = vec3(.065,.066,.098) + vec3(.096,.071,.040)*ModelFx.Fx.z;
            colorWithIBLandAO = color*gold*mix(.68,1.0,visibility) + (ibl+baseColor.rgb*fill)*visibility;
        } else {
            vec3 amber = vec3(2.27,2.03,1.82);
            vec3 fill = vec3(.083,.079,.072) + vec3(.020,.032,.045)*(1.0-max(n.y,0.0));
            colorWithIBLandAO = color*amber*mix(.64,1.0,visibility) + (ibl+baseColor.rgb*fill)*visibility;
        }
    }

    vec3 emissive = texture(EmissiveTextureEmissiveSampler, varying_TEXCOORD0).xyz * MaterialConstantBuffer.EmissiveFactor;
    if (ModelFx.LampShape.w > .5) {
        float pane = smoothstep(.015,.8,emissive.r);
        colorWithIBLandAO *= mix(vec3(1.0),vec3(.21,.32,.39),pane);
        emissive *= ModelFx.LampCenter.w;
    }

    highp vec3 result=colorWithIBLandAO+emissive*(1.0-ModelFx.Digital.w*.85);
    float holo=ModelFx.Digital.x*(1.0-ModelFx.Digital.y);
    if(ModelFx.Digital.z>=0.0) holo=layerH>ModelFx.Digital.z?1.0:0.0;
    float r=1.0-clamp(dot(n,v),0.0,1.0);
    float rim=r*r*r;
    if(holo>0.0) {
        float scan=pow(.5+.5*sin(varying_POSITION1.y*520.0-ModelFx.Fx.x*1.8),18.0);
        vec3 hologram=vec3(.035,.32,.48)*(.12+scan*1.4+rim*.7);
        result=mix(result,hologram,holo*.88);
    }
    if(ModelFx.Digital.z>=0.0) result+=vec3(.18,.58,.68)*exp(-abs(layerH-ModelFx.Digital.z)*300.0)*.5;
    if (ModelFx.LampShape.w < .5) {
        // The large ocean formations pick up a cool tide crest. Keep the
        // beacon's own feedback amber and the court's highlights pearly.
        vec3 cueTint=grade>6.5?vec3(.16,.74,.97):grade>5.5?vec3(.69,.65,1.0):vec3(1.0,.55,.12);
        result+=cueTint*ModelFx.Fx.y*(.12+rim*.5);
    }
    if(grade > 3.5 && grade < 4.5) {
        // The tall beacon's amber panes have a separate response from its bronze frame.
        float warm=smoothstep(.08,.26,baseColor.r-baseColor.b)*smoothstep(.16,.48,baseColor.r);
        float height=smoothstep(.585,.634,displayPosition.y)*(1.0-smoothstep(.725,.773,displayPosition.y));
        float tower=1.0-smoothstep(.10,.17,abs(displayPosition.x+.24));
        result+=vec3(1.0,.44,.078)*warm*height*tower*ModelFx.Fx.z;
    } else if(stars) result+=vec3(.10,.078,.125)*ModelFx.Fx.z*rim*(.45+.55*visibility);
    if(ModelFx.LampCenter.w>0.0) {
        highp vec3 toLamp=(ModelFx.LampCenter.xyz-varying_POSITION1.xyz)/max(ModelFx.LampShape.xyz,vec3(.001));
        float distanceSquared=dot(toLamp,toLamp);
        float facing=clamp(dot(n,toLamp)*inversesqrt(max(.0001,distanceSquared)),0.0,1.0);
        float bounce=1.0-smoothstep(.16,1.0,distanceSquared);
        vec3 lampTint=ModelFx.LampShape.w>.5?vec3(.82,.36,.09):stars?vec3(.45,.39,.67):vec3(.23,.65,.82);
        result+=(lampTint*baseColor.rgb*(.20+.80*facing)+lampTint*.029*rim)*bounce*ModelFx.LampCenter.w;
        // One warm lighthouse sweep passes over the actual town geometry after
        // ignition. Its angle is measured in model space so turning the town
        // does not detach the beam from the lighthouse.
        if(ModelFx.LampShape.w>1.001) {
            highp float progress=clamp(ModelFx.LampShape.w-1.01,0.0,1.0);
            highp vec2 fromTower=displayPosition.xz-vec2(.333924726,.085789707);
            highp float radius=length(fromTower);
            highp vec2 direction=vec2(cos(2.20+6.28318530718*progress),sin(2.20+6.28318530718*progress));
            highp float alignment=dot(fromTower/max(radius,.001),direction);
            highp float cone=smoothstep(.895,.984,alignment);
            highp float reach=1.0-.35*smoothstep(.35,1.45,radius);
            highp float fade=clamp(ModelFx.Fx.y,0.0,1.0);
            vec3 beam=vec3(1.14,.65,.25)*(.24+baseColor.rgb*.82);
            result+=beam*cone*reach*fade*(.32+.68*max(n.y,0.0))*ModelFx.LampCenter.w;
        }
        if(ModelFx.LampShape.w>.5)result+=baseColor.rgb*vec3(.105,.066,.035)*ModelFx.LampCenter.w;
    }
    if(distant){
        float luma=dot(result,vec3(.2126,.7152,.0722));
        vec3 haze=ocean?vec3(.010,.028,.041):stars?vec3(.019,.024,.044):vec3(.027,.034,.041);
        float trim = grade > 3.5 && grade < 4.5 ? .84 : .67;
        result=mix(result,vec3(luma),.19)*trim+haze;
    }
    // ACES fit, matching the original display intent; linear output goes to the sRGB target.
    result=clamp((result*(2.51*result+.03))/(result*(2.43*result+.59)+.14),0.0,1.0);
    out_var_SV_TARGET = vec4(result, baseColor.w);
}
