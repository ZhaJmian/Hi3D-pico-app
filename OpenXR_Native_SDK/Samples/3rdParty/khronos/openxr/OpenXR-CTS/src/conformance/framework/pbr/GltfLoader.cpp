// Copyright 2022-2024, The Khronos Group Inc.
//
// Based in part on code that is:
// Copyright (C) Microsoft Corporation.  All Rights Reserved
// Licensed under the MIT License. See License.txt in the project root for license information.
//
// SPDX-License-Identifier: MIT AND Apache-2.0

#include "GltfLoader.h"

#include "IGltfBuilder.h"
#include "PbrCommon.h"
#include "PbrMaterial.h"
#include "PbrModel.h"
#include "PbrSharedState.h"

#include "../openxr/OpenXR-CTS/src/conformance/framework/gltf/GltfHelper.h"

#include "xr_linear.h"

#include <openxr/openxr.h>
#include "../../tinygltf/tiny_gltf.h"

#include <cstdint>
#include <chrono>
#include <cmath>
#include <iterator>
#include <cstring>
#include <limits>
#include <map>
#include <stddef.h>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{

    float ReadComponent(const tinygltf::Model& m,const tinygltf::Accessor& a,size_t i,int c){
        const auto& bv=m.bufferViews.at(a.bufferView);const auto& b=m.buffers.at(bv.buffer).data;
        size_t step=tinygltf::GetComponentSizeInBytes(a.componentType);
        const auto* p=b.data()+bv.byteOffset+a.byteOffset+i*a.ByteStride(bv)+c*step;
        if(a.componentType==TINYGLTF_COMPONENT_TYPE_FLOAT){float v;memcpy(&v,p,4);return v;}
        if(a.componentType==TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT){uint16_t v;memcpy(&v,p,2);return a.normalized?v/65535.f:float(v);}
        if(a.componentType==TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE)return a.normalized?*p/255.f:float(*p);
        throw std::runtime_error("Unsupported skin component type");
    }
    void AddHierarchy(const tinygltf::Model& g,int n,Pbr::NodeIndex_t parent,Pbr::Model& m){
        const auto& node=g.nodes.at(n);
        auto id=m.AddNode(GltfHelper::ReadNodeLocalTransform(node),parent,node.name);
        m.GltfNodes.at(n)=id;
        for(int c:node.children)AddHierarchy(g,c,id,m);
    }
    // Load a glTF node from the tinygltf object model. This will process the node's mesh (if specified) and then recursively load the child
    // nodes too.
    void LoadNode(Pbr::NodeIndex_t parentNodeIndex, const tinygltf::Model& gltfModel, int nodeId,
                  GltfHelper::PrimitiveCache& primitiveCache, Gltf::PrimitiveBuilderMap& primitiveBuilderMap, Pbr::Model& model, const std::vector<std::vector<Pbr::NodeIndex_t>>& skinNodes)
    {
        const tinygltf::Node& gltfNode = gltfModel.nodes.at(nodeId);

        // Read the local transform for this node and add it into the Pbr Model.
        const Pbr::NodeIndex_t transformIndex = model.GltfNodes.at(nodeId);

        if (gltfNode.mesh != -1)  // Load the node's optional mesh when specified.
        {
            // A glTF mesh is composed of primitives.
            const tinygltf::Mesh& gltfMesh = gltfModel.meshes.at(gltfNode.mesh);
            for (const tinygltf::Primitive& gltfPrimitive : gltfMesh.primitives) {
                // Read the primitive data from the glTF buffers.
                const GltfHelper::Primitive& primitive = primitiveCache.ReadPrimitive(gltfPrimitive);

                // Insert or append the primitive into the PBR primitive builder. Primitives which use the same
                // material are appended to reduce the number of draw calls.
                Pbr::PrimitiveBuilder& primitiveBuilder = primitiveBuilderMap[gltfPrimitive.material];

                // Use the starting offset for vertices and indices since multiple glTF primitives can
                // be put into the same primitive builder.
                const uint32_t startVertex = (uint32_t)primitiveBuilder.Vertices.size();
                const uint32_t startIndex = (uint32_t)primitiveBuilder.Indices.size();

                // Convert the GltfHelper vertices into the PBR vertex format.
                primitiveBuilder.Vertices.resize(startVertex + primitive.Vertices.size());
                for (size_t i = 0; i < primitive.Vertices.size(); i++) {
                    const GltfHelper::Vertex& vertex = primitive.Vertices[i];
                    Pbr::Vertex pbrVertex{};
                    pbrVertex.Position = vertex.Position;
                    pbrVertex.Normal = vertex.Normal;
                    pbrVertex.Tangent = vertex.Tangent;
                    pbrVertex.Color0 = vertex.Color0;
                    pbrVertex.TexCoord0 = vertex.TexCoord0;
                    pbrVertex.ModelTransformIndex = transformIndex;
                    if(gltfNode.skin>=0){
                        const auto& skin=gltfModel.skins.at(gltfNode.skin);
                        const auto& jacc=gltfModel.accessors.at(gltfPrimitive.attributes.at("JOINTS_0"));
                        const auto& wacc=gltfModel.accessors.at(gltfPrimitive.attributes.at("WEIGHTS_0"));
                        float* weights=&pbrVertex.Weights.x;float total=0;
                        for(int k=0;k<4;++k){
                            size_t joint=size_t(ReadComponent(gltfModel,jacc,i,k));
                            if(joint>=skin.joints.size())throw std::runtime_error("Skin joint out of range");
                            pbrVertex.Joints[k]=skinNodes.at(gltfNode.skin).at(joint);
                            weights[k]=ReadComponent(gltfModel,wacc,i,k);total+=weights[k];
                        }
                        if(total<=0)throw std::runtime_error("Skin weights have zero sum");
                        for(int k=0;k<4;++k)weights[k]/=total;
                    }

                    primitiveBuilder.Vertices[i + startVertex] = pbrVertex;
                }

                // Insert indices with reverse winding order.
                primitiveBuilder.Indices.resize(startIndex + primitive.Indices.size());
                for (size_t i = 0; i < primitive.Indices.size(); i += 3) {
                    primitiveBuilder.Indices[startIndex + i + 0] = startVertex + primitive.Indices[i + 0];
                    primitiveBuilder.Indices[startIndex + i + 1] = startVertex + primitive.Indices[i + 2];
                    primitiveBuilder.Indices[startIndex + i + 2] = startVertex + primitive.Indices[i + 1];
                }

                primitiveBuilder.NodeIndices.insert(transformIndex);
            }
        }

        // Recursively load all children.
        for (const int childNodeId : gltfNode.children) {
            LoadNode(transformIndex, gltfModel, childNodeId, primitiveCache, primitiveBuilderMap, model, skinNodes);
        }
    }
}  // namespace

namespace Gltf
{
    void ModelBuilder::SharedInit()
    {
        m_pbrModel = std::make_shared<Pbr::Model>();

        GltfHelper::PrimitiveCache primitiveCache{*m_gltfModel};

        const int defaultSceneId = (m_gltfModel->defaultScene == -1) ? 0 : m_gltfModel->defaultScene;
        const tinygltf::Scene& defaultScene = m_gltfModel->scenes.at(defaultSceneId);

        m_pbrModel->GltfNodes.resize(m_gltfModel->nodes.size(),Pbr::NodeIndex_npos);
        for(int root:defaultScene.nodes)AddHierarchy(*m_gltfModel,root,Pbr::RootNodeIndex,*m_pbrModel);
        std::vector<std::vector<Pbr::NodeIndex_t>> skinNodes(m_gltfModel->skins.size());
        for(size_t s=0;s<m_gltfModel->skins.size();++s){
            const auto& skin=m_gltfModel->skins[s];
            for(size_t j=0;j<skin.joints.size();++j){
                XrMatrix4x4f ib;XrMatrix4x4f_CreateIdentity(&ib);
                if(skin.inverseBindMatrices>=0){const auto& ac=m_gltfModel->accessors.at(skin.inverseBindMatrices);for(int c=0;c<16;++c)ib.m[c]=ReadComponent(*m_gltfModel,ac,j,c);}
                auto parent=m_pbrModel->GltfNodes.at(skin.joints[j]);
                if(parent==Pbr::NodeIndex_npos)throw std::runtime_error("Joint missing from scene hierarchy");
                skinNodes[s].push_back(m_pbrModel->AddNode(ib,parent,"hi3d-skin-"+std::to_string(s)+"-"+std::to_string(j)));
            }
        }
        // Process the root scene nodes. The children will be processed recursively.
        for (const int rootNodeId : defaultScene.nodes) {
            LoadNode(Pbr::RootNodeIndex, *m_gltfModel, rootNodeId, primitiveCache, m_primitiveBuilderMap, *m_pbrModel, skinNodes);
        }
    }

    ModelBuilder::ModelBuilder(std::shared_ptr<const tinygltf::Model> gltfModel) : m_gltfModel(std::move(gltfModel))
    {
        SharedInit();
    }
    ModelBuilder::ModelBuilder(const uint8_t* buffer, uint32_t bufferBytes)
    {
        // Parse the GLB buffer data into a tinygltf model object.
        auto gltfModel = std::make_shared<tinygltf::Model>();
        std::string errorMessage;
        tinygltf::TinyGLTF loader;
        loader.SetImageLoader(GltfHelper::PassThroughKTX2, nullptr);
        if (!loader.LoadBinaryFromMemory(&*gltfModel, &errorMessage, nullptr /*warn*/, buffer, bufferBytes, ".")) {
            const auto msg =
                std::string("\r\nFailed to load gltf model (") + std::to_string(bufferBytes) + " bytes). Error: " + errorMessage;
            throw std::runtime_error(msg.c_str());
        }

        m_gltfModel = std::move(gltfModel);
        SharedInit();
    }

    std::shared_ptr<Pbr::Model> ModelBuilder::Build(Pbr::IGltfBuilder& b)
    {
        while (true) { auto result = BuildStep(b, 2.0); if (result) return result; }
    }

    std::shared_ptr<Pbr::Model> ModelBuilder::BuildStep(Pbr::IGltfBuilder& b, double budgetMs)
    {
        if (!m_pbrModel) throw std::logic_error("ModelBuilder already consumed");
        if (!(budgetMs > 0) || !std::isfinite(budgetMs)) throw std::invalid_argument("invalid upload budget");
        const auto began = std::chrono::steady_clock::now();
        do {
            if (!m_uploadingPrimitives && m_uploadIndex == m_primitiveBuilderMap.size()) {
                m_uploadingPrimitives = true; m_uploadIndex = 0;
            }
            if (m_uploadingPrimitives && m_uploadIndex == m_primitiveBuilderMap.size()) {
                b.DropLoaderCaches(); m_gltfModel.reset(); m_primitiveBuilderMap.clear(); m_materialMap.clear();
                return std::move(m_pbrModel);
            }
            auto it = std::next(m_primitiveBuilderMap.begin(), m_uploadIndex);
            const int index = it->first;
            if (m_uploadingPrimitives) {
                m_pbrModel->AddPrimitive(b.MakePrimitive(it->second, m_materialMap.at(index)));
                // Release CPU staging memory as each batch reaches the GPU.
                it->second.Vertices.clear(); it->second.Vertices.shrink_to_fit();
                it->second.Indices.clear(); it->second.Indices.shrink_to_fit();
                ++m_uploadIndex;
            } else if (index < 0) {
                m_materialMap[index] = b.CreateFlatMaterial({.5f,.5f,.5f,.5f}, .5f);
                ++m_uploadIndex;
            } else {
                const auto& source = m_gltfModel->materials.at(index);
                const auto material = GltfHelper::ReadMaterial(*m_gltfModel, source);
                if (m_textureSlot == 0) {
                    auto target = b.CreateMaterial(); target->Name = source.name;
                    target->SetDoubleSided(material.DoubleSided ? Pbr::DoubleSided::DoubleSided : Pbr::DoubleSided::NotDoubleSided);
                    target->SetAlphaBlended(material.AlphaMode == GltfHelper::AlphaModeType::Blend ? Pbr::BlendState::AlphaBlended : Pbr::BlendState::NotAlphaBlended);
                    auto& parameters = target->Parameters();
                    parameters.BaseColorFactor = material.BaseColorFactor;
                    parameters.MetallicFactor = material.MetallicFactor;
                    parameters.RoughnessFactor = material.RoughnessFactor;
                    parameters.EmissiveFactor = material.EmissiveFactor;
                    auto strength = source.extensions.find("KHR_materials_emissive_strength");
                    if (strength != source.extensions.end() && strength->second.Has("emissiveStrength")) {
                        float k = float(strength->second.Get("emissiveStrength").GetNumberAsDouble());
                        parameters.EmissiveFactor.x *= k; parameters.EmissiveFactor.y *= k; parameters.EmissiveFactor.z *= k;
                    }
                    parameters.OcclusionStrength = material.OcclusionStrength;
                    parameters.NormalScale = material.NormalTexture.Image ? material.NormalScale : 0.f;
                    parameters.AlphaCutoff = material.AlphaMode == GltfHelper::AlphaModeType::Mask ? material.AlphaCutoff : std::numeric_limits<float>::lowest();
                    m_materialMap[index] = std::move(target); m_textureSlot = 1;
                } else {
                    const auto& target = m_materialMap.at(index);
                    switch (m_textureSlot) {
                      case 1: b.LoadTexture(target, Pbr::ShaderSlots::BaseColor, material.BaseColorTexture.Image, material.BaseColorTexture.Sampler, true, Pbr::RGBA::White); break;
                      case 2: b.LoadTexture(target, Pbr::ShaderSlots::MetallicRoughness, material.MetallicRoughnessTexture.Image, material.MetallicRoughnessTexture.Sampler, false, Pbr::RGBA::White); break;
                      case 3: b.LoadTexture(target, Pbr::ShaderSlots::Emissive, material.EmissiveTexture.Image, material.EmissiveTexture.Sampler, true, Pbr::RGBA::White); break;
                      case 4: b.LoadTexture(target, Pbr::ShaderSlots::Normal, material.NormalTexture.Image, material.NormalTexture.Sampler, false, Pbr::RGBA::FlatNormal); break;
                      case 5: b.LoadTexture(target, Pbr::ShaderSlots::Occlusion, material.OcclusionTexture.Image, material.OcclusionTexture.Sampler, false, Pbr::RGBA::White); break;
                    }
                    if (++m_textureSlot == 6) { m_textureSlot = 0; ++m_uploadIndex; }
                }
            }
        } while (std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count() < budgetMs);
        return nullptr;
    }
}  // namespace Gltf
