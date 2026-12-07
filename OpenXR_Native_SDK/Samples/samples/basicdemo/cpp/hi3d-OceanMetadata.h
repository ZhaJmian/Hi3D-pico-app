#pragma once
#include <array>
#include <vector>
#include <string>
namespace OceanMeta {
struct Bounds { float cx,cy,cz,sx,sy,sz; };
inline const Bounds Ocean={0.000000000f,0.194580005f,0.000001266f,0.729000063f,0.434610012f,0.459002542f};
inline const Bounds Town={0.000004143f,0.002072737f,-0.000005066f,1.000109136f,0.648879319f,0.963290513f};
inline const std::array<Bounds,8> Groups={{{-0.121516297f,0.274059565f,0.012272024f,0.315136689f,0.194393578f,0.278605085f},{0.004391485f,0.194457487f,-0.058615667f,0.610771942f,0.334736260f,0.263201717f},{-0.034359439f,0.222966287f,0.000336487f,0.652072102f,0.283909643f,0.168173015f},{-0.145329280f,0.072143166f,0.149831668f,0.144609939f,0.070869575f,0.125756682f},{0.193866884f,0.138217464f,0.071580475f,0.213235641f,0.117279842f,0.080638251f},{-0.004598180f,0.076992083f,0.020106037f,0.662206333f,0.092396257f,0.393153868f},{-0.001195257f,0.221595529f,-0.122626076f,0.701047625f,0.368536059f,0.079899636f},{-0.004073506f,0.200570354f,-0.003680601f,0.702683135f,0.335147633f,0.379100049f}}};
inline const std::array<std::vector<std::string>,8> Nodes={{{"Whale_Primary","Whale_School_0","Whale_School_1"},{"Citadel","Citadel_Wing_Left","Citadel_Wing_Right"},{"Jellyfish_Left","Jellyfish_Right"},{"Crab"},{"Submarine_Primary","Submarine_Small"},{"Reef_Left","Reef_Right","Reef_Back_Left","Reef_Back_Right","Reef_Front_Small_0","Reef_Front_Small_1"},{"Arcade_Left","Arcade_Right"},{"Gorgonian_Fan_0","Gorgonian_Fan_1","Gorgonian_Fan_2","Gorgonian_Fan_3","Plankton_Jelly_0","Plankton_Jelly_1","Plankton_Jelly_2","Plankton_Jelly_3","Fish_School"}}};
inline const std::array<const char*,8> Labels={{"机械鲸","海底城堡","机械水母","机械蟹","潜航器","珊瑚礁","雕花拱架","海底生态"}};
inline const std::array<const char*,8> Cards={{"ocean/hi3d-card-whale.png","ocean/hi3d-card-citadel.png","ocean/hi3d-card-jellyfish.png","ocean/hi3d-card-crab.png","ocean/hi3d-card-submarine.png","ocean/hi3d-card-reef.png","ocean/hi3d-card-architecture.png","ocean/hi3d-card-habitat.png"}};
inline const std::vector<std::string> AssemblyOnly={"Base","Seabed_Assembly","Submarine_Cyan_Wake","Resin_Ocean","Resin_Surface"};
}
