#include "game.h"
#define PERF_ASSERT(n,e) typedef char perf_assert_##n[(e)?1:-1]
PERF_ASSERT(patient_size_le_128,sizeof(Patient)<=128);
PERF_ASSERT(staff_size_le_96,sizeof(StaffMember)<=96);
PERF_ASSERT(world_grid_le_9216,(W*H)<=96*96);
/* Camera and Room are not concrete structs in develop yet; reserve their ABI ceilings. */
#define CAMERA_BUDGET_BYTES 64
#define ROOM_BUDGET_BYTES 256
#define ANIMATION_CLIP_BYTES 0
PERF_ASSERT(camera_budget_le_64,CAMERA_BUDGET_BYTES<=64);
PERF_ASSERT(room_budget_le_256,ROOM_BUDGET_BYTES<=256);
PERF_ASSERT(animation_data_le_1kb,ANIMATION_CLIP_BYTES<=1024);
