#pragma once
namespace Cape {
inline constexpr float ForestHeight[]={15.8f,17.2f,19.f,12.2f,14.3f,17.1f,13.2f,8.2f,9.3f,10.4f,13.1f,9.6f,12.4f,7.2f};
inline constexpr float ForestRadius[]={3.41f,3.13f,3.2f,3.24f,3.76f,3.86f,3.87f,3.11f,3.48f,3.64f,2.61f,3.28f,2.51f,3.14f};
inline constexpr int CanopyCount=UE_ARRAY_COUNT(ForestHeight);
static_assert(CanopyCount==UE_ARRAY_COUNT(ForestRadius));
}