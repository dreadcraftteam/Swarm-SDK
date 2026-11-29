//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose:
//
//============================================================================//

#include <math.h>
#include "blobulator/Util/Constants.h"
#include "blobulator/Timer.h"
#include "blobulator/Util/FastTrunc.h"
#include "blobulator/SmartArray.h"
#include "blobulator/Point3D.h"
#include "blobulator/Implicit/VolumetricSweepRenderer.h"
#include "blobulator/Implicit/ParticleCache.h"
#include "VertexBuffer_inl.h"

#if (RENDER_API==VALVE_API)
	#include "tier0/vprof.h"
	#include "engine/ivdebugoverlay.h"
#endif

#if (DRAWING_TRIS==1)
	#include "ImpConstTable_Winding_CCW2_tris.h"
#else
	#include "ImpConstTable_Winding_CCW2.h"
#endif

#include "memdbgon.h"

#if (RENDER_MODE == RENDER_VOLUMETRIC)
//
// Preprocessor macros
//
#define USHORT_MAX (0xFFFF)

// A quick way to check if a float is negative.
#define ISNEG(f) (*(int*)(&(f)) & 0x80000000)

//
// Static factors that control how isosurface is rendered
//

// Cubewidth is the size of a voxel on a side.
// Increase to speed up rendering, reduce quality
#define DEFAULT_CUBEWIDTH 0.8f

float VolumetricSweepRenderer::cubewidth = DEFAULT_CUBEWIDTH;
float VolumetricSweepRenderer::oneOverCubewidth = 1.0f / DEFAULT_CUBEWIDTH;
int VolumetricSweepRenderer::cornerInfoSize = sizeof(CornerInfo);

#if (DYNAMIC_FACTORS == 0)
	#define BLR_CONST const
#else
	#define BLR_CONST
#endif

// Constants for isosurface generation
BLR_CONST float VolumetricSweepRenderer::cutoffR = 3.3f; // 3.3 min... 3.5 better... 3.0 is much faster but doesn't look as good
BLR_CONST float VolumetricSweepRenderer::renderR = 1.3f; // 1.3... or 1.4

// These are derived from the constants above. Used to accelerate
// drawing code
BLR_CONST float VolumetricSweepRenderer::cutoffRSq = VolumetricSweepRenderer::cutoffR * VolumetricSweepRenderer::cutoffR;
BLR_CONST float VolumetricSweepRenderer::scaler = 1.0f / (sqrtf(2.0f) * VolumetricSweepRenderer::cutoffR);
BLR_CONST float VolumetricSweepRenderer::scalerSq = VolumetricSweepRenderer::scaler*VolumetricSweepRenderer::scaler;
BLR_CONST float VolumetricSweepRenderer::scaledRenderRSq = VolumetricSweepRenderer::renderR * VolumetricSweepRenderer::renderR * VolumetricSweepRenderer::scalerSq;
BLR_CONST float VolumetricSweepRenderer::threshold = 0.25f + VolumetricSweepRenderer::scaledRenderRSq * VolumetricSweepRenderer::scaledRenderRSq - VolumetricSweepRenderer::scaledRenderRSq;
BLR_CONST float VolumetricSweepRenderer::oneOverThreshold = 1.0f / VolumetricSweepRenderer::threshold;
BLR_CONST float VolumetricSweepRenderer::addAmt = 0.25f;
BLR_CONST short VolumetricSweepRenderer::fieldCalcSteps = short(VolumetricSweepRenderer::cutoffR * VolumetricSweepRenderer::oneOverCubewidth);

#undef BLR_CONST

bool VolumetricSweepRenderer::tile_mode = false;
int VolumetricSweepRenderer::marginNCubes = 0;
float VolumetricSweepRenderer::marginWidth = 0;

Point3D VolumetricSweepRenderer::outerDimensions = Point3D();
Point3D VolumetricSweepRenderer::innerDimensions = Point3D();

//
// Declaration of timing variables
//

#if (SPEED_TEST==1)
long recurse_depth = 0;
long voxel_count = 0;
long sample_count = 0;
long cum_time_diff = 0;

int no_datapoints = 0;

int aa = 0;
int bb = 0;
int tt = 0;
int zz = 0;
#endif

//
// User Declared Function pointers
//

static bool DOFASTCALL (*calc_sign)(const cube_index_t ix, const cube_index_t iy, const cube_index_t iz, const float x, const float y, const float z, PARTICLE_CACHE_CLASS* pCache) = NULL;
static void DOFASTCALL (*calc_sign2)(const cube_index_t ix, const cube_index_t iy, const cube_index_t iz, const  float x, const float y, const float z, CornerInfo* const cornerInfo, PARTICLE_CACHE_CLASS* pCache) = NULL;
static void DOFASTCALL (*calc_corner)(const cube_index_t ix, const cube_index_t iy, const cube_index_t iz, const float x, const float y, const float z, CornerInfo* const cornerInfo, PARTICLE_CACHE_CLASS* pCache) = NULL;
static void DOFASTCALL (*calc_vertex)(const  float x, const float y, const float z, const int edge, const CornerInfo* corner1, const CornerInfo* corner2, VERTEX_BUFFER_CLASS* vertexBuffer) = NULL;

//
// VolumetricSweepRenderer static member functions
//
void VolumetricSweepRenderer::setCalcSignFunc(bool DOFASTCALL (*calc_sign_ptr)(const cube_index_t ix, const cube_index_t iy, const cube_index_t iz, const float x, const float y, const float z, PARTICLE_CACHE_CLASS* pCache))
{
	calc_sign = calc_sign_ptr;
}

void VolumetricSweepRenderer::setCalcSign2Func(void DOFASTCALL (*calc_sign2_ptr)(const cube_index_t ix, const cube_index_t iy, const cube_index_t iz, const float x, const float y, const float z, CornerInfo* const cornerInfo, PARTICLE_CACHE_CLASS* pCache))
{
	calc_sign2 = calc_sign2_ptr;
}

void VolumetricSweepRenderer::setCalcCornerFunc(int _cornerInfoSize, void DOFASTCALL (*calc_corner_ptr)(const cube_index_t ix, const cube_index_t iy, const cube_index_t iz, const float x, const float y, const float z, CornerInfo* const cornerInfo, PARTICLE_CACHE_CLASS* pCache))
{
	calc_corner = calc_corner_ptr;
	Assert(_cornerInfoSize >= sizeof(CornerInfo));

	// Round up extraCornerDataSize to a multiple of 16 to allow for proper SSE alignment
	// TODO: Ideally I should only require this when compiling with SSE.
	cornerInfoSize = (((_cornerInfoSize + 15) / 16) * 16);
	Assert(cornerInfoSize % 16 == 0);
}

void VolumetricSweepRenderer::setCalcVertexFunc(void DOFASTCALL (*calc_vertex_ptr)(const  float x, const float y, const float z, const int edge, const CornerInfo* corner1, const CornerInfo* corner2, VERTEX_BUFFER_CLASS* vertexBuffer))
{
	calc_vertex = calc_vertex_ptr;
}

void VolumetricSweepRenderer::setCubeWidth(float _cubewidth)
{
	if(_cubewidth == cubewidth)
		return;

	changeCubeWidth(_cubewidth);
	recalculateDimensions();

	// Note that this will also affect the bounding box of cubes.
}

void VolumetricSweepRenderer::setCutoffR(float _cutoffR)
{
	if(_cutoffR == cutoffR)
		return;

	changeRadii(_cutoffR, renderR);
	recalculateDimensions();

	// Note that this will also affect the bounding box of cubes.
}

void VolumetricSweepRenderer::setRenderR(float _renderR)
{
	if(_renderR == renderR)
		return;

	changeRadii(cutoffR, _renderR);
	recalculateDimensions();

	// Note that this will also affect the bounding box of cubes.
}

float VolumetricSweepRenderer::getCubeWidth()
{
	return cubewidth;
}

float VolumetricSweepRenderer::getCutoffR()
{
	return cutoffR;
}

float VolumetricSweepRenderer::getRenderR()
{
	return renderR;
}

int VolumetricSweepRenderer::getMarginNCubes()
{
	return marginNCubes;
}

float VolumetricSweepRenderer::getMarginWidth()
{
	return marginWidth;
}

Point3D& VolumetricSweepRenderer::getInnerDimensions()
{
	return innerDimensions;
}

void VolumetricSweepRenderer::changeCubeWidth(float _cubewidth)
{
	cubewidth = _cubewidth;
	oneOverCubewidth = 1.0f / cubewidth;
}

void VolumetricSweepRenderer::changeRadii(float _cutoffR, float _renderR)
{
#if (DYNAMIC_FACTORS == 1)
	if(_renderR >= _cutoffR)
		_renderR = _cutoffR;

	cutoffR = _cutoffR;
	renderR = _renderR;

	// These are derived from the constants above
	cutoffRSq = cutoffR * cutoffR;
	scaler = 1.0f / (sqrtf(2.0f) * cutoffR);
	scalerSq = scaler*scaler;
	scaledRenderRSq = renderR * renderR * scalerSq;
	threshold = 0.25f + scaledRenderRSq * scaledRenderRSq - scaledRenderRSq;
	oneOverThreshold = 1.0f / threshold;
	addAmt = 0.25f;
#else
	IMP_PRINT("Can't change Radii if factors are not dynamic\n");
#endif
}

void VolumetricSweepRenderer::recalculateDimensions()
{
	fieldCalcSteps = short(cutoffR * oneOverCubewidth);

	float fudgeFactor = 0.001f; // Just in case, so we don't go too small on the marginNCubes, and get killed by rounding error
	marginNCubes = round_up(cutoffR/cubewidth + fudgeFactor); 
	marginWidth = marginNCubes * cubewidth;

	outerDimensions.set(xsize*cubewidth, ysize*cubewidth, zsize*cubewidth);
	innerDimensions.set((xsize-marginNCubes*2)*cubewidth, (ysize-marginNCubes*2)*cubewidth, (zsize-marginNCubes*2)*cubewidth);
}

//
// VolumetricSweepRenderer class member functions
//

VolumetricSweepRenderer::VolumetricSweepRenderer() 
	: offset(0,0,0)
	, n_alloced_slice_corners(0)
	, n_alloced_slice_corner_infos(0)
	, n_alloced_slice_todo_lists(0)
	, maxNoSlicesToDraw(-1)
#if (IMP_PROFILE == 1)
	, n_frames(0)
	, n_tiles(0)
	, memory_total(0)
	, start_time(0)
#endif
{
	pCache = new PARTICLE_CACHE_CLASS();
	vertexBuffer = new VERTEX_BUFFER_CLASS();
	vertexBuffer->init();

	// NOTE: This is a fudge which is necessary
	// because there are several static variables
	// that don't have defaults
	static bool firstTime = true;

	if(firstTime)
	{
		recalculateDimensions();
		firstTime = false;
	}

	for(int i = 0; i < xsizeP2; i++)
	{
		slices[i].corners = NULL;
	}
}

void VolumetricSweepRenderer::recalculateBB()
{
	outerBBMins = offset-(outerDimensions*0.5f);
	outerBBMaxs = offset+(outerDimensions*0.5f);

	innerBBMins = offset-(innerDimensions*0.5f);
	innerBBMaxs = offset+(innerDimensions*0.5f);
}

void VolumetricSweepRenderer::setOffset(Point3D const& _offset)
{
	offset = _offset;

	recalculateBB();
	pCache->setOffset(_offset); // This is used by the regular 3D particle cache
}

// Call this to begin a frame
void VolumetricSweepRenderer::beginFrame(bool _tile_mode, void* pRenderContext)
{
#if (RENDER_API==VALVE_API)
	VPROF_BUDGET( "IsoSurface", "Blobulator" );
#endif

#if (IMP_PROFILE == 1)
	if(n_frames == 100)
	{
		__int64 end_time = get_time();
		float time_per_frame = float(end_time - start_time) / float(get_freq() * 100);
		IMP_PRINT("Render time per frame = %f ms (%f fps)\n", time_per_frame, 1.0f/time_per_frame);
		n_frames = 0;
	}
	if(n_frames == 0)
		start_time = get_time();

	n_frames++;
#endif

	tile_mode = _tile_mode;
	vertexBuffer->beginFrame(pRenderContext);
}

// Remember to set offset before calling beginTile
void VolumetricSweepRenderer::beginTile(const Point3D & offset)
{
#if (RENDER_API==VALVE_API)
	VPROF_BUDGET( "IsoSurface", "Blobulator" );
#endif

#if (SPEED_TEST==1)
	long start_time = clock();
#endif

	setOffset(offset);
	pCache->beginTile();
	vertexBuffer->beginTile();
}

bool VolumetricSweepRenderer::isParticleWithinBounds(ImpParticle* p)
{
	return (p->center[0] > outerBBMins[0] && p->center[0] < outerBBMaxs[0] &&
			p->center[1] > outerBBMins[1] && p->center[1] < outerBBMaxs[1] &&
			p->center[2] > outerBBMins[2] && p->center[2] < outerBBMaxs[2]);
}

// Call this to add particles
void VolumetricSweepRenderer::addParticle(ImpParticle* p, bool skipBoundsCheck)
{
	if(skipBoundsCheck || isParticleWithinBounds(p))
	{
		particles.pushAutoSize(p);
		pCache->addParticle(p);
	}
}

// Call this to draw the particles
void VolumetricSweepRenderer::endTile()
{
#if (RENDER_API==VALVE_API)
	VPROF_BUDGET( "IsoSurface", "Blobulator" );
#endif

	pCache->buildCache(cubewidth, cutoffR, outerBBMins, outerBBMaxs);

	render_slices();

#if (IMP_PROFILE == 1)
	memory_total += (unused_slice_corners.size * sizeof(CubeInfo) * ysizeP1 * zsizeP1);
	for(int i = 0; i < unused_corner_info.size; i++)
	{
		memory_total += (unused_corner_info[i].max_size);
	}
	for(int i = 0; i < unused_todo_lists.size; i++)
	{
		memory_total += (unused_todo_lists[i].capacity * sizeof(YZ));
	}

	n_tiles++;
	if(n_tiles == 100)
	{
		IMP_PRINT("VolumetricSweepRenderer avg max memory usage = %f\n", float(memory_total) / (100.0f * 1000000.0f));
		n_tiles = 0;
		memory_total = 0;
	}
#endif

	particles.size = 0;
	vertexBuffer->endTile();
	pCache->endTile();

	// Print out stats
#if (SPEED_TEST==1)
	long time_diff = clock() - start_time;
	cum_time_diff += time_diff;
	no_datapoints ++;
	IMP_PRINT("n=%d t=%f\n", no_datapoints, (float)cum_time_diff / (float)no_datapoints);
#endif

#if (MEMORY_TEST==1)
	int n_alloced_corners = 0;

	for(int i = 0; i < unused_slice_data.size; i++)
	{
		n_alloced_corners += unused_slice_data[i]->corner_info.capacity / cornerInfoSize;
	}
	IMP_PRINT("n slices=%d, n corners=%d\n", n_alloced_slices, n_alloced_corners );
	IMP_PRINT("slice_size=%d B, corners_size=%d B\n", n_alloced_slices*sizeof(CubeInfo)*ysizeP1*zsizeP1, n_alloced_corners*sizeof(CornerInfo));
#endif
}

void VolumetricSweepRenderer::endFrame()
{
#if (RENDER_API==VALVE_API)
	VPROF_BUDGET( "IsoSurface", "Blobulator" );
#endif

	vertexBuffer->endFrame();
}

// I use cornerInfoNo == 0 to mean that that corner
// is not calculated. That means that we should never
// write into corner_info[0]. Thus, when corner_info
// is empty, corner_info_size == 1.
#define EMPTY_CORNER_INFO_SIZE 1

void VolumetricSweepRenderer::allocSliceCorners(Slice_t* slice)
{
	if(slice->corners == NULL)
	{
		if(unused_slice_corners.size > 0)
		{
			slice->corners = unused_slice_corners.pop();
		}
		else
		{
			slice->corners = (slice_corners_t)calloc(ysizeP1 * zsizeP1, sizeof(CornerInfo));
			n_alloced_slice_corners ++;
			IMP_PRINT("Allocated %d slice corner arrays\n", n_alloced_slice_corners);
		}
	}

	if(slice->corner_info.capacity == 0)
	{
		if(unused_corner_info.size > 0)
		{
			slice->corner_info = unused_corner_info.pop();
		}
		else
		{
			slice->corner_info.resize(16*cornerInfoSize);
			slice->corner_info.size = EMPTY_CORNER_INFO_SIZE;
			n_alloced_slice_corner_infos ++;
			IMP_PRINT("Allocated %d slice corner info arrays\n", n_alloced_slice_corner_infos);
		}
	}
}

// Note: storing y and z inside of corner info seems to about
// double the clearing time (from 1% to 2%) but it also
// seems to save on the time in calc_corner that it used to
// take to insert y and z and on the time in render_slice to check
// that the array is big enough!!
void VolumetricSweepRenderer::deallocSliceCorners(Slice_t* slice)
{
	Assert(slice->corners != NULL && slice->corner_info.capacity != NULL);

	byte* ci_pointer = slice->corner_info.a;

	for(int i = 0; i < slice->corner_info.size; i++)
	{
		CornerInfo* ci = (CornerInfo*)&(ci_pointer[i*cornerInfoSize]); // TODO: It might be faster to calculate this as a byte offset multiplying i by cornerInfoSize
		slice->corners[ci->y][ci->z].everything = 0;
	}
	
#if(KEEP_MAX_SIZE == 1)
	slice->corner_info.max_size = max(slice->corner_info.max_size, slice->corner_info.size);
#endif

	// TODO: Rather than having this uglyness, I should use 0xFFFF as
	// the identifier for an empty corner info, allowing the size to be
	// 0 when there are no corner_infos
	slice->corner_info.size = EMPTY_CORNER_INFO_SIZE;
	
	unused_slice_corners.pushAutoSize(slice->corners);
	slice->corners = NULL;
	unused_corner_info.pushAutoSize(slice->corner_info);
	slice->corner_info.size = 0;
	slice->corner_info.capacity = 0;
	slice->corner_info.a = NULL;
}

void VolumetricSweepRenderer::allocSliceTodoList(Slice_t* slice)
{
	if(slice->todo_list.capacity == 0)
	{
		if(unused_todo_lists.size > 0)
		{
			slice->todo_list = unused_todo_lists.pop();
		}
		else
		{
			slice->todo_list.resize(16);
			n_alloced_slice_todo_lists ++;
			IMP_PRINT("Allocated %d todo lists\n", n_alloced_slice_todo_lists);
		}
	}
}

void VolumetricSweepRenderer::deallocSliceTodoList(Slice_t* slice)
{
	Assert(slice->todo_list.capacity >= 0);

	unused_todo_lists.pushAutoSize(slice->todo_list);
	slice->todo_list.size = 0;
	slice->todo_list.capacity = 0;
	slice->todo_list.a = NULL;
}

void VolumetricSweepRenderer::render_slices()
{
	int noSlicesDrawn = 0;
	polygonizationEnabled = true;

	Slice_t* prev_slice;
	Slice_t* cur_slice;
	Slice_t* next_slice;

	for(int x = 0; x < xsize; x++)
	{
		cur_slice = &(slices[x+1]);

		if(cur_slice->todo_list.size > 0 || cur_slice->seed_list.size > 0
#if (SEED_MULTISLICE == 1 || SEED_SIDEWAYS == 1)
				|| cur_slice->try_seed_list.size > 0
#endif
			)
		{
			if(noSlicesDrawn == maxNoSlicesToDraw)
			{
				polygonizationEnabled = false;
			}
			if(polygonizationEnabled)
			{
				last_slice_drawn = x;
			}

			noSlicesDrawn ++;

			// Make sure this and next slice have
			// corner arrays allocated
			prev_slice = &(slices[x]);
			next_slice = &(slices[x+2]);

			allocSliceTodoList(prev_slice);

			// Wrong: We don't allocate a todo list for the current slice because the current slice uses the recursion stack!
			allocSliceTodoList(cur_slice);
			allocSliceTodoList(next_slice);

			allocSliceCorners(cur_slice);
			allocSliceCorners(next_slice);
			pCache->beginSlice(x);
			pCache->beginSlice(x+1);

			// Corners for this slice are on cur_slice and next_slice
			// TODOs for prev slice are on prev_slice
			// TODOs for this slice are on cur_slice
			// TODOs for next slice are on next_slice
			render_slice(x, prev_slice, cur_slice, next_slice);

			bool prev_slice_done = (prev_slice->todo_list.size==0 && prev_slice->seed_list.size==0);
			Assert(cur_slice->todo_list.size==0 && cur_slice->seed_list.size==0); // cur_slice_done
			bool next_slice_done = (next_slice->todo_list.size==0 && next_slice->seed_list.size==0);

#if (SEED_MULTISLICE == 1 || SEED_SIDEWAYS == 1)
			prev_slice_done = prev_slice_done && prev_slice->try_seed_list.size == 0;
			Assert(cur_slice->try_seed_list.size == 0);
			next_slice_done = next_slice_done && next_slice->try_seed_list.size == 0;
#endif

			deallocSliceTodoList(cur_slice);

			if(prev_slice_done)
			{
				deallocSliceTodoList(prev_slice);
				deallocSliceCorners(cur_slice);
				pCache->endSlice(x);
			}

			if(next_slice_done)
			{
				deallocSliceTodoList(next_slice);
				deallocSliceCorners(next_slice);
				pCache->endSlice(x+1);
			}

			// If on previous slice, there is something to do do that.
			// Otherwise, go to next slice.
			if(!prev_slice_done && x>0)
			{
				// Go down if there is work to do on previous slice!
				x -= 2;
			}
		}
	}
}

// Note: We only force a bounds check when seeding
// if DO_BOUNDS_CHECK is set to 1. calcSign2 will
// also have a forced bounds check in such a case
// which will do appropriate bounds checking on the borders.
#define BOUNDS_CHECK_OFF(a)

// This function should only be called on cubes that haven't been done.
DOINLINE void DOFASTCALL VolumetricSweepRenderer::render_slice(const cube_index_t x, Slice_t* prev_slice, Slice_t* cur_slice, Slice_t* next_slice)
{
	float fx[2];
	fx[0] = (float(x) * cubewidth) + outerBBMins[0];
	fx[1] = fx[0] + cubewidth;

	const slice_corners_t cur_cubes = cur_slice->corners;
	int cur_corner_info_no = cur_slice->corner_info.size;

	const slice_corners_t next_cubes = next_slice->corners;
	int next_corner_info_no = next_slice->corner_info.size;

#if (SEED_MULTISLICE==1)
	while(cur_slice->try_seed_list.size > 0)
	{
		YZ temp = cur_slice->try_seed_list.pop();
			
		if(cur_slice->corners[temp.y][temp.z].doneAbove)
		{
			continue;
		}

		float fy = temp.y*cubewidth + outerBBMins[1];
		float fz = temp.z*cubewidth + outerBBMins[2];

		if(calc_sign(x+1,temp.y,temp.z, fx[1], fy, fz, pCache) && !calc_sign(x,temp.y,temp.z, fx[0], fy, fz, pCache))
		{
			cur_slice->seed_list.pushAutoSize(temp);
		}
	}
#endif

#if (SEED_SIDEWAYS == 1)
	while(cur_slice->try_seed_list.size > 0)
	{
		YZ temp = cur_slice->try_seed_list.pop();
		int y = temp.y;
		int z = temp.z;

		// TODO: Take the particle's scaling of the radius into account
		int max_iters = fieldCalcSteps + 2; // the radius of the field + 2 (one to account for possible rounding error, and one to allow steping beyond the field)

		float fz = z*cubewidth + outerBBMins[2];
		float fy = y*cubewidth + outerBBMins[1];

		for(int iter = 0; iter < max_iters; iter++)
		{
			Assert(x >= 0 && x < xsizeP1 && y >= 0 && y < ysizeP1 && z >= 0 && z < zsizeP1);

			if(!calc_sign(x,y,z, fx[0], fy, fz, pCache) 
#if (DO_BOUNDS_CHECK == 1)
					|| x == 0 || y == 0 || z == 0
#endif
				)
			{
				YZ todo = {y, z};
				cur_slice->seed_list.pushAutoSize(todo);
				break;
			}
			else
			{
				y -= 1;
				fy -= cubewidth;
				Assert(y >= 0); // calc sign should always return true when y == 0 if the cache correctly forces field values to 0 at borders.
			}
		}
	}
#endif

	while(true)
	{
#if (BREADTH_FIRST == 1)
		if(recursion_stack_src.size == 0)
		{
#endif
			YZ temp;
			if(cur_slice->todo_list.size > 0)
			{
				temp = cur_slice->todo_list.pop();
			}
			else if(cur_slice->seed_list.size > 0)
			{
				temp = cur_slice->seed_list.pop();
			}
			else
			{
				break;
			}

			if(cur_slice->corners[temp.y][temp.z].doneAbove)
			{
				continue;
			}

			cur_slice->corners[temp.y][temp.z].doneAbove = true;
			next_slice->corners[temp.y][temp.z].doneBelow = true;
			recursion_stack_src.push2AutoSize(temp.y, temp.z);
#if (BREADTH_FIRST == 1)
		}
#endif

		do {		
			/*
				This code retrieves the field values at the corners from cache
				or calculates them if they are not in cache.
			*/

			const cube_index_t z = recursion_stack_src.pop();
			const cube_index_t y = recursion_stack_src.pop();
			
			// TODO: Might speed things up I also had an x+1, y+1 and z+1 variable
			// Then, I wouldn't need to calculate those all over the place.

			// TODO: If a corner is outside of the area that will get polygonized,
			// then we only need to calculate a sign there, not a field value.
			// I can replace calc_corner with another function if we're in a non-rendered area.
			// (However, I need to be careful with corners that are at the boundary between
			// the rendered and non-rendered areas. I need a clever, fast way to compute all of that.
			// The check can be: a) check if you're outside of cube (using code already written).
			// b) if outside of cube, do a second check to see if you're outside the cube by one element.
			
			bool polygonize_cube = polygonizationEnabled;
			void DOFASTCALL (*calc_corner_func)(const cube_index_t ix, const cube_index_t iy, const cube_index_t iz, const  float x, const float y, const float z, CornerInfo* const cornerInfo, PARTICLE_CACHE_CLASS* pCache) = calc_corner;
			
			if(tile_mode)
			{
				// When tiling, there's no point drawing cubes in the margin
				if(x < marginNCubes || x >= xsize-marginNCubes || y < marginNCubes || y >= ysize-marginNCubes || z < marginNCubes || z >= zsize-marginNCubes)
				{
					polygonize_cube = false;
					if(x < marginNCubes-1 || x > xsize-marginNCubes ||
					   y < marginNCubes-1 || y > ysize-marginNCubes ||
					   z < marginNCubes-1 || z > zsize-marginNCubes)
					{
						calc_corner_func = calc_sign2;
					}
				}
			}

			float fy[2];
			float fz[2];
			
			fy[0] = (float(y) * cubewidth) + outerBBMins[1];
			fy[1] = fy[0] + cubewidth;
			fz[0] = (float(z) * cubewidth) + outerBBMins[2];
			fz[1] = fz[0] + cubewidth;
			
			// TODO: I can store these in arrays and use lookups (as I did before)
			// Note: The above can be calculated with three mmx instructions:
			// initialize [fy0,fy1,fz0,fz1] = ((y,y+1,z,z+1)*cubewidth + (outerBBMins[1],outerBBMins[1],outerBBMins[2],outerBBMins[2])
			// or         [fy0,fy1,fz0,fz1] = ((y,y,z,z)*cubewidth + (outerBBMins[1],outerBBMins[1]+cw,outerBBMins[2],outerBBMins[2]+cw)

			CornerInfo* cubeCorners[8];
			int index = 0;

			// TODO: Could pass the data for the three slices as an array of size 3...
			// Then, I could pass that into calc_corner, and calc_corner could then
			// pick the appropriate array for itself!

			recursion_stack_dest.ensureAdditionalCapacity(8); // four elements of size 2

			// NOTE: I modify the size here to be the true size in bytes of the corner info array.
			// This is necessary for the ensureAdditionalCapacity call to function correctly.
			cur_slice->corner_info.size = cur_corner_info_no * cornerInfoSize;
			cur_slice->corner_info.ensureAdditionalCapacity(4*cornerInfoSize);
			next_slice->corner_info.size = next_corner_info_no * cornerInfoSize;
			next_slice->corner_info.ensureAdditionalCapacity(4*cornerInfoSize);

			// NOTE: The reason I do this here instead of at the beginning of the function
			// is because the array may bet moved when it is resized by ensureAdditionalCapacity
			byte* const cur_corner_info = cur_slice->corner_info.a;
			byte* const next_corner_info = next_slice->corner_info.a;

			// When we access the cubes array in binary order 000,001,010, the compiler optimize the code for us... yay =)
			// TODO: Accessing cubes could be much faster if I use offsets wisely
			// TODO: I could store the isneg value as a 0/1 inside cubeCorners->cornerinfo...
			// then I would just have to shift a little in the other direction... no ISNEG necessary
			CubeInfo* const cube0 = &(cur_cubes[y][z]);
			if(cube0->cornerInfoNo == 0)
			{
				cube0->cornerInfoNo = cur_corner_info_no;
				CornerInfo* cornerInfo = (CornerInfo*)&(cur_corner_info[cur_corner_info_no*cornerInfoSize]);
				cur_corner_info_no++;
				calc_corner_func(x,y,z,fx[0], fy[0], fz[0], cornerInfo, pCache);
			}
			
			cubeCorners[0] = (CornerInfo*)&(cur_corner_info[cube0->cornerInfoNo*cornerInfoSize]);
			index |= ISNEG(cubeCorners[0]->value) >> 31; // LBF
			
			CubeInfo* const cube1 = &(cur_cubes[y][z+1]);
			if(cube1->cornerInfoNo == 0)
			{
				cube1->cornerInfoNo = cur_corner_info_no;
				CornerInfo* cornerInfo = (CornerInfo*)&(cur_corner_info[cur_corner_info_no*cornerInfoSize]);
				cur_corner_info_no++;
				calc_corner_func(x,y,z+1,fx[0], fy[0], fz[1], cornerInfo, pCache);
			}

			cubeCorners[1] = (CornerInfo*)&(cur_corner_info[cube1->cornerInfoNo*cornerInfoSize]);
			index |= ISNEG(cubeCorners[1]->value) >> 30; // LBN

			CubeInfo* const cube2 = &(cur_cubes[y+1][z]);
			if(cube2->cornerInfoNo == 0)
			{
				cube2->cornerInfoNo = cur_corner_info_no;
				CornerInfo* cornerInfo = (CornerInfo*)&(cur_corner_info[cur_corner_info_no*cornerInfoSize]);	
				cur_corner_info_no++;
				calc_corner_func(x,y+1,z,fx[0], fy[1], fz[0], cornerInfo, pCache);
			}

			cubeCorners[2] = (CornerInfo*)&(cur_corner_info[cube2->cornerInfoNo*cornerInfoSize]);
			index |= ISNEG(cubeCorners[2]->value) >> 29; // LTF
			
			CubeInfo* const cube3 = &(cur_cubes[y+1][z+1]);
			if(cube3->cornerInfoNo == 0)
			{
				cube3->cornerInfoNo = cur_corner_info_no;
				CornerInfo* cornerInfo = (CornerInfo*)&(cur_corner_info[cur_corner_info_no*cornerInfoSize]);
				cur_corner_info_no++;
				calc_corner_func(x,y+1,z+1,fx[0], fy[1], fz[1], cornerInfo, pCache);
			}

			cubeCorners[3] = (CornerInfo*)&(cur_corner_info[cube3->cornerInfoNo*cornerInfoSize]);
			index |= ISNEG(cubeCorners[3]->value) >> 28; // * LTN;

			CubeInfo* const cube4 = &(next_cubes[y][z]);
			if(cube4->cornerInfoNo == 0)
			{
				cube4->cornerInfoNo = next_corner_info_no;
				CornerInfo* cornerInfo = (CornerInfo*)&(next_corner_info[next_corner_info_no*cornerInfoSize]);
				next_corner_info_no++;
				calc_corner_func(x+1,y,z,fx[1], fy[0], fz[0], cornerInfo, pCache);
			}

			cubeCorners[4] = (CornerInfo*)&(next_corner_info[cube4->cornerInfoNo*cornerInfoSize]);
			index |= ISNEG(cubeCorners[4]->value) >> 27; // RBF;

			CubeInfo* const cube5 = &(next_cubes[y][z+1]);
			if(cube5->cornerInfoNo == 0)
			{
				cube5->cornerInfoNo = next_corner_info_no;
				CornerInfo* cornerInfo = (CornerInfo*)&(next_corner_info[next_corner_info_no*cornerInfoSize]);
				next_corner_info_no++;
				calc_corner_func(x+1,y,z+1,fx[1], fy[0], fz[1], cornerInfo, pCache);
			}

			cubeCorners[5] = (CornerInfo*)&(next_corner_info[cube5->cornerInfoNo*cornerInfoSize]);
			index |= ISNEG(cubeCorners[5]->value) >> 26; // RBN;

			CubeInfo* const cube6 = &(next_cubes[y+1][z]);
			if(cube6->cornerInfoNo == 0)
			{
				cube6->cornerInfoNo = next_corner_info_no;
				CornerInfo* cornerInfo = (CornerInfo*)&(next_corner_info[next_corner_info_no*cornerInfoSize]);
				next_corner_info_no++;
				calc_corner_func(x+1,y+1,z,fx[1], fy[1], fz[0], cornerInfo, pCache);
			}

			cubeCorners[6] = (CornerInfo*)&(next_corner_info[cube6->cornerInfoNo*cornerInfoSize]);
			index |= ISNEG(cubeCorners[6]->value) >> 25; // RTF;

			CubeInfo* const cube7 = &(next_cubes[y+1][z+1]);
			if(cube7->cornerInfoNo == 0)
			{
				cube7->cornerInfoNo = next_corner_info_no;
				CornerInfo* cornerInfo = (CornerInfo*)&(next_corner_info[next_corner_info_no*cornerInfoSize]);
				next_corner_info_no++;
				calc_corner_func(x+1,y+1,z+1,fx[1], fy[1], fz[1], cornerInfo, pCache);
			}

			cubeCorners[7] = (CornerInfo*)&(next_corner_info[cube7->cornerInfoNo*cornerInfoSize]);
			index |= ISNEG(cubeCorners[7]->value) >> 24; // RTN;

#ifdef ERROR_CHECK
			if(cur_cubes[y][z].done == false)
			{
				IMP_PRINT("MAJOR ERROR... in render_slice... already done");
				return;
			}

			// error if this cube does not intersect surface
			if(index == 0 || index == 255)
			{
				IMP_PRINT("ERROR: render_slice was called on a cube[%d,%d,%d] with no surface intersection (index=%d)\n", x, y, z, index);
			}
#endif
			/*
				This is the polygonization code
			*/

			if(polygonize_cube)
			{
				vertexBuffer->beginCube(x);

				static const int edgeOffsets[12][6] = {{0,0,0,2,0,1},{0,0,0,1,0,2},{0,0,1,1,1,3},{0,1,0,2,2,3}, {0,0,0,0,0,4},{0,0,1,0,1,5},{0,1,0,0,2,6},{0,1,1,0,3,7}, {1,0,0,2,4,5},{1,0,0,1,4,6},{1,0,1,1,5,7},{1,1,0,2,6,7}};
				const char * const table = (const char*)&(drawTable[index]);

				// TODO: I can make this loop a little smarter if I have a -2 for
				// end of list, and just exit the loop upon seeing that. Right now,
				// I need two -1s in a row before I exit.
				int counter = 0;
				int edgeno = table[counter];

				while(edgeno != -1)
				{
#if (DRAWING_STRIPS==1)
					vertexBuffer->beginTriStrip();
					do
					{
#endif
						// generate vertex position and normal data
						const int *edgeOffset = edgeOffsets[edgeno];
						const int edgea = edgeOffset[3];
							
						CornerInfo* const corner1 = cubeCorners[edgeOffset[4]];

						vbId_t* const id = &(corner1->edges[edgea]);

						if(vertexBuffer->isIdValid(id))
						{
							vertexBuffer->drawVertex(id);
						}
						else
						{
							vertexBuffer->beginVertex(id);
							const CornerInfo* const corner2 = cubeCorners[edgeOffset[5]];
							calc_vertex(fx[edgeOffset[0]], fy[edgeOffset[1]], fz[edgeOffset[2]], edgea, corner1, corner2, vertexBuffer);
							vertexBuffer->endVertex(id);
						}

#if (DRAWING_STRIPS==1)
						counter ++;
						edgeno = table[counter];
					} while(edgeno != -1);

					vertexBuffer->endTriStrip();
#endif
					counter ++;
					edgeno = table[counter];
				}

				vertexBuffer->endCube();
			}

		} while(recursion_stack_src.size > 0);

#if (BREADTH_FIRST == 1)
		recursion_stack_src.swapData(recursion_stack_dest);
#endif
	}

	// NOTE: Here, I store back the size in CornerInfos back into the
	// corner info arrays (rather than the size in bytes). It is important
	// that there are no returns in the code above that could prevent this
	// from executing.
	cur_slice->corner_info.size = cur_corner_info_no;
	next_slice->corner_info.size = next_corner_info_no;
}
#endif // RENDER_VOLUMETRIC