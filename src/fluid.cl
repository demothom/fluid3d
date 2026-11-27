
/* sources:
 *  http://http.developer.nvidia.com/GPUGems3/gpugems3_ch30.html
 *  http://http.developer.nvidia.com/GPUGems/gpugems_ch38.html
 *  http://users.skynet.be/fquake/
 */

//#define ADVECTION_LOCAL_MEM
//#define MACCORMACK_LOCAL_MEM
//#define JACOBI_LOCAL_MEM
//#define DIVERGENCE_LOCAL_MEM
//#define PROJECT_LOCAL_MEM
/*
#define SIZE_X 128
#define SIZE_Y SIZE_X
#define SIZE_Z SIZE_X
*/
#define GROUPSIZE_X 16
#define GROUPSIZE_Y 4
#define GROUPSIZE_Z 4

#define ADVECT_HALO 2
#define WORKITEMS 1

#define ADVECT_GROUPSIZE_X GROUPSIZE_X
#define ADVECT_GROUPSIZE_Y GROUPSIZE_Y
#define ADVECT_GROUPSIZE_Z GROUPSIZE_Z

#define ADVECT_TILESIZE_X WORKITEMS * ADVECT_GROUPSIZE_X + 2 * ADVECT_HALO
#define ADVECT_TILESIZE_Y WORKITEMS * ADVECT_GROUPSIZE_Y + 2 * ADVECT_HALO
#define ADVECT_TILESIZE_Z WORKITEMS * ADVECT_GROUPSIZE_Z + 2 * ADVECT_HALO


#define MACCORMACK_GROUPSIZE_X GROUPSIZE_X
#define MACCORMACK_GROUPSIZE_Y GROUPSIZE_Y
#define MACCORMACK_GROUPSIZE_Z GROUPSIZE_Z

#define JACOBI_GROUPSIZE_X GROUPSIZE_X
#define JACOBI_GROUPSIZE_Y GROUPSIZE_Y
#define JACOBI_GROUPSIZE_Z GROUPSIZE_Z

#define JACOBI_TILESIZE_X WORKITEMS * JACOBI_GROUPSIZE_X + 2
#define JACOBI_TILESIZE_Y WORKITEMS * JACOBI_GROUPSIZE_Y + 2
#define JACOBI_TILESIZE_Z WORKITEMS * JACOBI_GROUPSIZE_Z + 2

#define DIVERGENCE_GROUPSIZE_X GROUPSIZE_X
#define DIVERGENCE_GROUPSIZE_Y GROUPSIZE_Y
#define DIVERGENCE_GROUPSIZE_Z GROUPSIZE_Z

#define PROJECT_GROUPSIZE_X GROUPSIZE_X
#define PROJECT_GROUPSIZE_Y GROUPSIZE_Y
#define PROJECT_GROUPSIZE_Z GROUPSIZE_Z

#define ROTATION_GROUPSIZE 16

struct mat4
{
    float4 r0;
    float4 r1;
    float4 r2;
    float4 r3;
};

int getIdx(int4 pos)
{
    int4 size = (int4)(SIZE_X, SIZE_Y, SIZE_Z, 0);
    pos = clamp(pos, (int4)(0), size - 1);
    return pos.x + size.x * (pos.y + size.y * pos.z);
}

int getIdxJ(int4 pos)
{
    int4 size = (int4)(SIZE_X / 4, SIZE_Y, SIZE_Z, 0);
    pos = clamp(pos, (int4)(0), size - 1);
    return pos.x + size.x * (pos.y + size.y * pos.z);
}

#ifdef JACOBI_LOCAL_MEM
void loadLocalMemJacobi(
    __global float4 *x,
    __local float4 tile[JACOBI_TILESIZE_X][JACOBI_TILESIZE_Y][JACOBI_TILESIZE_Z])
{
    int4 idx = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);
    int4 Lidx = (int4)(get_local_id(0) + 1, get_local_id(1) + 1, get_local_id(2) + 1, 0);
    int4 size = (int4)(get_local_size(0), get_local_size(1), get_local_size(2), 0);

    if(Lidx.x >= size.x) {
        if(Lidx.y >= size.y) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x - size.x][Lidx.y - size.y][Lidx.z - size.z]
                    = x[getIdxJ(idx + (int4)(-size.x, -size.y, -size.z, 0))];
            }

            tile[Lidx.x - size.x][Lidx.y - size.y][Lidx.z]
                = x[getIdxJ(idx + (int4)(-size.x, -size.y, 0, 0))];

            if(Lidx.z < 2 * 1) {
                tile[Lidx.x - size.x][Lidx.y - size.y][Lidx.z + size.z]
                    = x[getIdxJ(idx + (int4)(-size.x, -size.y,  size.z, 0))];
            }
        }

        if(Lidx.z >= size.z) {
            tile[Lidx.x - size.x][Lidx.y][Lidx.z - size.z]
                = x[getIdxJ(idx + (int4)(-size.x, 0, -size.z, 0))];
        }

        tile[Lidx.x - size.x][Lidx.y][Lidx.z]
            = x[getIdxJ(idx + (int4)(-size.x, 0, 0, 0))];

        if(Lidx.z < 2 * 1) {
            tile[Lidx.x - size.x][Lidx.y][Lidx.z + size.z]
                = x[getIdxJ(idx + (int4)(-size.x, 0,  size.z, 0))];
        }

        if(Lidx.y < 2 * 1) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x - size.x][Lidx.y + size.y][Lidx.z - size.z]
                    = x[getIdxJ(idx + (int4)(-size.x,  size.y, -size.z, 0))];
            }

            tile[Lidx.x - size.x][Lidx.y + size.y][Lidx.z]
                = x[getIdxJ(idx + (int4)(-size.x,  size.y, 0, 0))];

            if(Lidx.z < 2 * 1) {
                tile[Lidx.x - size.x][Lidx.y + size.y][Lidx.z + size.z]
                    = x[getIdxJ(idx + (int4)(-size.x,  size.y,  size.z, 0))];
            }
        }
    }

    for(int i = 0; i < WORKITEMS; i++) {
        if(Lidx.y >= size.y) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x + i * size.x][Lidx.y - size.y][Lidx.z - size.z]
                    = x[getIdxJ(idx + (int4)(i * size.x, -size.y, -size.z, 0))];
            }

            tile[Lidx.x + i * size.x][Lidx.y - size.y][Lidx.z]
                = x[getIdxJ(idx + (int4)(i * size.x, -size.y, 0, 0))];

            if(Lidx.z < 2) {
                tile[Lidx.x + i * size.x][Lidx.y - size.y][Lidx.z + size.z]
                    = x[getIdxJ(idx + (int4)(i * size.x, -size.y,  size.z, 0))];
            }
        }

        if(Lidx.z >= size.z) {
            tile[Lidx.x + i * size.x][Lidx.y][Lidx.z - size.z]
                = x[getIdxJ(idx + (int4)(i * size.x, 0, -size.z, 0))];
        }

        tile[Lidx.x + i * size.x][Lidx.y][Lidx.z]
            = x[getIdxJ(idx + (int4)(i * size.x, 0, 0, 0))];

        if(Lidx.z < 2) {
            tile[Lidx.x + i * size.x][Lidx.y][Lidx.z + size.z]
                = x[getIdxJ(idx + (int4)(i * size.x, 0,  size.z, 0))];
        }

        if(Lidx.y < 2) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x + i * size.x][Lidx.y + size.y][Lidx.z - size.z]
                    = x[getIdxJ(idx + (int4)(i * size.x,  size.y, -size.z, 0))];
            }

            tile[Lidx.x + i * size.x][Lidx.y + size.y][Lidx.z]
                = x[getIdxJ(idx + (int4)(i * size.x,  size.y, 0, 0))];

            if(Lidx.z < 2) {
                tile[Lidx.x + i * size.x][Lidx.y + size.y][Lidx.z + size.z]
                    = x[getIdxJ(idx + (int4)(i * size.x,  size.y,  size.z, 0))];
            }
        }
    }

    if(Lidx.x < 2) {
        if(Lidx.y >= size.y) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x + WORKITEMS * size.x][Lidx.y - size.y][Lidx.z - size.z]
                    = x[getIdxJ(idx + (int4)(WORKITEMS * size.x, -size.y, -size.z, 0))];
            }

            tile[Lidx.x + WORKITEMS * size.x][Lidx.y - size.y][Lidx.z]
                = x[getIdxJ(idx + (int4)(WORKITEMS * size.x, -size.y, 0, 0))];

            if(Lidx.z < 2) {
                tile[Lidx.x + WORKITEMS * size.x][Lidx.y - size.y][Lidx.z + size.z]
                    = x[getIdxJ(idx + (int4)(WORKITEMS * size.x, -size.y,  size.z, 0))];
            }
        }

        if(Lidx.z >= size.z) {
            tile[Lidx.x + WORKITEMS * size.x][Lidx.y][Lidx.z - size.z]
                = x[getIdxJ(idx + (int4)(WORKITEMS * size.x, 0, -size.z, 0))];
        }

        tile[Lidx.x + WORKITEMS * size.x][Lidx.y][Lidx.z]
            = x[getIdxJ(idx + (int4)(WORKITEMS * size.x, 0, 0, 0))];

        if(Lidx.z < 2) {
            tile[Lidx.x + WORKITEMS * size.x][Lidx.y][Lidx.z + size.z]
                = x[getIdxJ(idx + (int4)(WORKITEMS * size.x, 0,  size.z, 0))];
        }

        if(Lidx.y < 2) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x + WORKITEMS * size.x][Lidx.y + size.y][Lidx.z - size.z]
                    = x[getIdxJ(idx + (int4)(WORKITEMS * size.x,  size.y, -size.z, 0))];
            }

            tile[Lidx.x + WORKITEMS * size.x][Lidx.y + size.y][Lidx.z]
                = x[getIdxJ(idx + (int4)(WORKITEMS * size.x,  size.y, 0, 0))];

            if(Lidx.z < 2) {
                tile[Lidx.x + WORKITEMS * size.x][Lidx.y + size.y][Lidx.z + size.z]
                    = x[getIdxJ(idx + (int4)(WORKITEMS * size.x,  size.y,  size.z, 0))];
            }
        }
    }

    barrier(CLK_LOCAL_MEM_FENCE);
}
#endif //JACOBI_LOCAL_MEM

#ifdef ADVECTION_LOCAL_MEM
void loadLocalMemAdvect(
    __global const float4 *x,
    __local float4 tile[ADVECT_TILESIZE_X][ADVECT_TILESIZE_Y][ADVECT_TILESIZE_Z])
{
    int4 idx = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);
    int4 Lidx = (int4)(get_local_id(0) + ADVECT_HALO, get_local_id(1) + ADVECT_HALO, get_local_id(2) + ADVECT_HALO, 0);
    int4 size = (int4)(get_local_size(0), get_local_size(1), get_local_size(2), 0);

    if(Lidx.x >= size.x) {
        if(Lidx.y >= size.y) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x - size.x][Lidx.y - size.y][Lidx.z - size.z]
                    = x[getIdx(idx + (int4)(-size.x, -size.y, -size.z, 0))];
            }

            tile[Lidx.x - size.x][Lidx.y - size.y][Lidx.z]
                = x[getIdx(idx + (int4)(-size.x, -size.y, 0, 0))];

            if(Lidx.z < 2 * ADVECT_HALO) {
                tile[Lidx.x - size.x][Lidx.y - size.y][Lidx.z + size.z]
                    = x[getIdx(idx + (int4)(-size.x, -size.y,  size.z, 0))];
            }
        }

        if(Lidx.z >= size.z) {
            tile[Lidx.x - size.x][Lidx.y][Lidx.z - size.z]
                = x[getIdx(idx + (int4)(-size.x, 0, -size.z, 0))];
        }

        tile[Lidx.x - size.x][Lidx.y][Lidx.z]
            = x[getIdx(idx + (int4)(-size.x, 0, 0, 0))];

        if(Lidx.z < 2 * ADVECT_HALO) {
            tile[Lidx.x - size.x][Lidx.y][Lidx.z + size.z]
                = x[getIdx(idx + (int4)(-size.x, 0,  size.z, 0))];
        }

        if(Lidx.y < 2 * ADVECT_HALO) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x - size.x][Lidx.y + size.y][Lidx.z - size.z]
                    = x[getIdx(idx + (int4)(-size.x,  size.y, -size.z, 0))];
            }

            tile[Lidx.x - size.x][Lidx.y + size.y][Lidx.z]
                = x[getIdx(idx + (int4)(-size.x,  size.y, 0, 0))];

            if(Lidx.z < 2 * ADVECT_HALO) {
                tile[Lidx.x - size.x][Lidx.y + size.y][Lidx.z + size.z]
                    = x[getIdx(idx + (int4)(-size.x,  size.y,  size.z, 0))];
            }
        }
    }

    for(int i = 0; i < WORKITEMS; i++) {
        if(Lidx.y >= size.y) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x + i * size.x][Lidx.y - size.y][Lidx.z - size.z]
                    = x[getIdx(idx + (int4)(i * size.x, -size.y, -size.z, 0))];
            }

            tile[Lidx.x + i * size.x][Lidx.y - size.y][Lidx.z]
                = x[getIdx(idx + (int4)(i * size.x, -size.y, 0, 0))];

            if(Lidx.z < 2 * ADVECT_HALO) {
                tile[Lidx.x + i * size.x][Lidx.y - size.y][Lidx.z + size.z]
                    = x[getIdx(idx + (int4)(i * size.x, -size.y,  size.z, 0))];
            }
        }

        if(Lidx.z >= size.z) {
            tile[Lidx.x + i * size.x][Lidx.y][Lidx.z - size.z]
                = x[getIdx(idx + (int4)(i * size.x, 0, -size.z, 0))];
        }

        tile[Lidx.x + i * size.x][Lidx.y][Lidx.z]
            = x[getIdx(idx + (int4)(i * size.x, 0, 0, 0))];

        if(Lidx.z < 2 * ADVECT_HALO) {
            tile[Lidx.x + i * size.x][Lidx.y][Lidx.z + size.z]
                = x[getIdx(idx + (int4)(i * size.x, 0,  size.z, 0))];
        }

        if(Lidx.y < 2 * ADVECT_HALO) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x + i * size.x][Lidx.y + size.y][Lidx.z - size.z]
                    = x[getIdx(idx + (int4)(i * size.x,  size.y, -size.z, 0))];
            }

            tile[Lidx.x + i * size.x][Lidx.y + size.y][Lidx.z]
                = x[getIdx(idx + (int4)(i * size.x,  size.y, 0, 0))];

            if(Lidx.z < 2 * ADVECT_HALO) {
                tile[Lidx.x + i * size.x][Lidx.y + size.y][Lidx.z + size.z]
                    = x[getIdx(idx + (int4)(i * size.x,  size.y,  size.z, 0))];
            }
        }
    }

    if(Lidx.x < 2 * ADVECT_HALO) {
        if(Lidx.y >= size.y) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x + WORKITEMS * size.x][Lidx.y - size.y][Lidx.z - size.z]
                    = x[getIdx(idx + (int4)(WORKITEMS * size.x, -size.y, -size.z, 0))];
            }

            tile[Lidx.x + WORKITEMS * size.x][Lidx.y - size.y][Lidx.z]
                = x[getIdx(idx + (int4)(WORKITEMS * size.x, -size.y, 0, 0))];

            if(Lidx.z < 2 * ADVECT_HALO) {
                tile[Lidx.x + WORKITEMS * size.x][Lidx.y - size.y][Lidx.z + size.z]
                    = x[getIdx(idx + (int4)(WORKITEMS * size.x, -size.y,  size.z, 0))];
            }
        }

        if(Lidx.z >= size.z) {
            tile[Lidx.x + WORKITEMS * size.x][Lidx.y][Lidx.z - size.z]
                = x[getIdx(idx + (int4)(WORKITEMS * size.x, 0, -size.z, 0))];
        }

        tile[Lidx.x + WORKITEMS * size.x][Lidx.y][Lidx.z]
            = x[getIdx(idx + (int4)(WORKITEMS * size.x, 0, 0, 0))];

        if(Lidx.z < 2 * ADVECT_HALO) {
            tile[Lidx.x + WORKITEMS * size.x][Lidx.y][Lidx.z + size.z]
                = x[getIdx(idx + (int4)(WORKITEMS * size.x, 0,  size.z, 0))];
        }

        if(Lidx.y < 2 * ADVECT_HALO) {
            if(Lidx.z >= size.z) {
                tile[Lidx.x + WORKITEMS * size.x][Lidx.y + size.y][Lidx.z - size.z]
                    = x[getIdx(idx + (int4)(WORKITEMS * size.x,  size.y, -size.z, 0))];
            }

            tile[Lidx.x + WORKITEMS * size.x][Lidx.y + size.y][Lidx.z]
                = x[getIdx(idx + (int4)(WORKITEMS * size.x,  size.y, 0, 0))];

            if(Lidx.z < 2 * ADVECT_HALO) {
                tile[Lidx.x + WORKITEMS * size.x][Lidx.y + size.y][Lidx.z + size.z]
                    = x[getIdx(idx + (int4)(WORKITEMS * size.x,  size.y,  size.z, 0))];
            }
        }
    }
    barrier(CLK_LOCAL_MEM_FENCE);
}


float4 localInterpolateReadAdvect(
    __local float4 x[ADVECT_TILESIZE_X][ADVECT_TILESIZE_Y][ADVECT_TILESIZE_Z],
    float4 pos)
{
    float4 fidx = floor(pos);
    pos -= fidx;
    int4 idx = (int4)((int)fidx.x + ADVECT_HALO, (int)fidx.y + ADVECT_HALO, (int)fidx.z + ADVECT_HALO, 0);
    idx -= (int4)(get_group_id(0) * get_local_size(0) * WORKITEMS, get_group_id(1) * get_local_size(1), get_group_id(2) * get_local_size(2), 0);

    float4 ldb = x[idx.x + 1][idx.y + 1][idx.z + 1];
    float4 ldf = x[idx.x + 1][idx.y + 1][idx.z];
    float4 lub = x[idx.x + 1][idx.y][idx.z + 1];
    float4 luf = x[idx.x + 1][idx.y][idx.z];
    float4 rdb = x[idx.x][idx.y + 1][idx.z + 1];
    float4 rdf = x[idx.x][idx.y + 1][idx.z];
    float4 rub = x[idx.x][idx.y][idx.z + 1];
    float4 ruf = x[idx.x][idx.y][idx.z];

    return mix(mix(mix(ldb, ldf, pos.z), mix(lub, luf, pos.z), pos.y),
               mix(mix(rdb, rdf, pos.z), mix(rub, ruf, pos.z), pos.y), pos.x);
}
#endif // ADVECTION_LOCAL_MEM

float4 globalInterpolateRead(
    __global const float4 *x,
    float4 pos)
{
    float4 fidx = floor(pos);
    pos -= fidx;
    int4 idx = (int4)((int)fidx.x, (int)fidx.y, (int)fidx.z, 0);

    float4 ldb = x[getIdx(idx + (int4)(1, 1, 1, 0))];
    float4 ldf = x[getIdx(idx + (int4)(1, 1, 0, 0))];
    float4 lub = x[getIdx(idx + (int4)(1, 0, 1, 0))];
    float4 luf = x[getIdx(idx + (int4)(1, 0, 0, 0))];
    float4 rdb = x[getIdx(idx + (int4)(0, 1, 1, 0))];
    float4 rdf = x[getIdx(idx + (int4)(0, 1, 0, 0))];
    float4 rub = x[getIdx(idx + (int4)(0, 0, 1, 0))];
    float4 ruf = x[getIdx(idx)];

    return mix(mix(mix(ruf, rub, pos.z), mix(rdf, rdb, pos.z), pos.y),
               mix(mix(luf, lub, pos.z), mix(ldf, ldb, pos.z), pos.y),
               pos.x);
}

float globalInterpolateReadF(
    __global const float *x,
    float4 pos)
{
    float4 fidx = floor(pos);
    pos -= fidx;
    int4 idx = (int4)((int)fidx.x, (int)fidx.y, (int)fidx.z, 0);

    float ldb = x[getIdx(idx + (int4)(1, 1, 1, 0))];
    float ldf = x[getIdx(idx + (int4)(1, 1, 0, 0))];
    float lub = x[getIdx(idx + (int4)(1, 0, 1, 0))];
    float luf = x[getIdx(idx + (int4)(1, 0, 0, 0))];
    float rdb = x[getIdx(idx + (int4)(0, 1, 1, 0))];
    float rdf = x[getIdx(idx + (int4)(0, 1, 0, 0))];
    float rub = x[getIdx(idx + (int4)(0, 0, 1, 0))];
    float ruf = x[getIdx(idx)];

    return mix(mix(mix(ruf, rub, pos.z), mix(rdf, rdb, pos.z), pos.y),
               mix(mix(luf, lub, pos.z), mix(ldf, ldb, pos.z), pos.y),
               pos.x);
}

__kernel void jacobi(
    __global const float4 *div,
    __global const float4 *pressure_in,
    __global float4 *pressure_out)
{
    int4 idx = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);
    float4 p;

    //if(idx.x >= SIZE_X / 4) return;

#ifdef JACOBI_LOCAL_MEM
    __local float4 tile[JACOBI_TILESIZE_X][JACOBI_TILESIZE_Y][JACOBI_TILESIZE_Z];
    loadLocalMemJacobi(pressure_in, tile);

    int4 Lidx = (int4)(get_local_id(0) + 1, get_local_id(1) + 1, get_local_id(2) + 1, 0);
    float4 pL, pR, pD, pU, pB, pF;

    for(int i = 0; i < WORKITEMS; i++)
    {
        pL = (float4)(tile[Lidx.x - 1][Lidx.y][Lidx.z].w,
                             tile[Lidx.x][Lidx.y][Lidx.z].xyz);
        pR = (float4)(tile[Lidx.x][Lidx.y][Lidx.z].yzw,
                             tile[Lidx.x + 1][Lidx.y][Lidx.z].x);
        pD = tile[Lidx.x][Lidx.y - 1][Lidx.z];
        pU = tile[Lidx.x][Lidx.y + 1][Lidx.z];
        pB = tile[Lidx.x][Lidx.y][Lidx.z - 1];
        pF = tile[Lidx.x][Lidx.y][Lidx.z + 1];

        p = (1.0f / 6.0f) * (pL + pR + pD + pU + pB + pF - div[getIdxJ(idx)]);

        pressure_out[getIdxJ(idx)] = p;

        idx.x += JACOBI_GROUPSIZE_X;
        Lidx.x += JACOBI_GROUPSIZE_X;
    }

#else
    float4 pL = (float4)(pressure_in[getIdxJ(idx + (int4)(-1, 0, 0, 0))].w,
                         pressure_in[getIdxJ(idx)].xyz);
    float4 pR = (float4)(pressure_in[getIdxJ(idx)].yzw,
                         pressure_in[getIdxJ(idx + (int4)( 1, 0, 0, 0))].x);
    float4 pD = pressure_in[getIdxJ(idx + (int4)( 0,-1, 0, 0))];
    float4 pU = pressure_in[getIdxJ(idx + (int4)( 0, 1, 0, 0))];
    float4 pB = pressure_in[getIdxJ(idx + (int4)( 0, 0,-1, 0))];
    float4 pF = pressure_in[getIdxJ(idx + (int4)( 0, 0, 1, 0))];

    p = (1.0f / 6.0f) * (pL + pR + pD + pU + pB + pF - div[getIdxJ(idx)]);

    pressure_out[getIdxJ(idx)] = p;
#endif //JACOBI_LOCAL_MEM
}
/*
__kernel void jacobi(
    __global const float *div,
    __global const float *pressure_in,
    __global float *pressure_out)
{
    int4 idx = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);
    float p;

    float pL = pressure_in[getIdx(idx + (int4)(-1, 0, 0, 0))];
    float pR = pressure_in[getIdx(idx + (int4)( 1, 0, 0, 0))];
    float pD = pressure_in[getIdx(idx + (int4)( 0,-1, 0, 0))];
    float pU = pressure_in[getIdx(idx + (int4)( 0, 1, 0, 0))];
    float pB = pressure_in[getIdx(idx + (int4)( 0, 0,-1, 0))];
    float pF = pressure_in[getIdx(idx + (int4)( 0, 0, 1, 0))];

    p = (1.0f / 6.0f) * (pL + pR + pD + pU + pB + pF - div[getIdx(idx)]);

    pressure_out[getIdx(idx)] = p;
//#endif //JACOBI_LOCAL_MEM
}
*/
__kernel void addForce(
    __global float4 *velocity,
    float4 mousepos,
    float4 dir,
    float4 up,
    float dT,
    float b,
    uint force)
{
    int idx = getIdx((int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0));
    float4 pos = (float4)((float)get_global_id(0), (float)get_global_id(1), (float)get_global_id(2), 0.0f);
    float4 v = velocity[idx];

    if(force)
    {
        float r2 = dot(pos - mousepos, pos - mousepos);

        if(r2 < SIZE_X / 2.f)
        {
              v += exp(-r2 * 1.f/SIZE_X) * (float4)(2.f * dT * dir.xyz, 0.0f);
              v.w += exp(-r2 * 1.f/SIZE_X) * (0.75f * dT + .25f * fast_length(dir));
        }

    }
    v += b * dT * v.w * up;

    velocity[idx] = v;
}


__kernel void advect(
    __global const float4 *velocity,
    __global const float4 *x_in,
    __global float4 *x_out,
    float dT)
{
    int4 idx = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);
    float4 v = velocity[getIdx(idx)];
    float4 pos = (float4)((float)idx.x, (float)idx.y, (float)idx.z, 0.0f);
    pos -= 1.f * dT * v;
    float4 out;

#ifdef ADVECTION_LOCAL_MEM
    __local float4 tile[ADVECT_TILESIZE_X][ADVECT_TILESIZE_Y][ADVECT_TILESIZE_Z];

    loadLocalMemAdvect(x_in, tile);
    if( all(isgreaterequal(pos, (float4)((float)get_group_id(0) * get_local_size(0) - (float)(ADVECT_HALO - 1),
                                         (float)get_local_id(1) * get_local_size(1) - (float)(ADVECT_HALO - 1),
                                         (float)get_local_id(2) * get_local_size(2) - (float)(ADVECT_HALO - 1), 0.0f)))
        && all(islessequal(pos, (float4)((float)(get_group_id(0) + 1) * get_local_size(0) + (float)(ADVECT_HALO - 1),
                                         (float)(get_local_id(1) + 1) * get_local_size(1) + (float)(ADVECT_HALO - 1),
                                         (float)(get_local_id(2) + 1) * get_local_size(2) + (float)(ADVECT_HALO - 1), 0.0f))))
    {
        out = localInterpolateReadAdvect(tile, pos);
    } else {
        out = globalInterpolateRead(x_in, pos);
    }
#else
    out = globalInterpolateRead(x_in, pos);

#endif //ADVECTION_LOCAL_MEM
    x_out[getIdx(idx)] = out;
}



__kernel void advectMacCormack(
    __global const float4 *phi_n,
    __global const float4 *phi_n_1_hat,
    __global const float4 *phi_n_hat,
    __global float4 *phi_n_1,
    float dT)
{
    int4 idx = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);
    float4 v = phi_n_1_hat[getIdx(idx)];
    float4 pos = (float4)((float)idx.x, (float)idx.y, (float)idx.z, 0.0f);
    pos -= 1.f * dT * v;

    float4 fidx = floor(pos);
    pos -= fidx;
    int4 i = (int4)((int)fidx.x, (int)fidx.y, (int)fidx.z, 0);

    float4 ldb = phi_n_1_hat[getIdx(i + (int4)(1, 1, 1, 0))];
    float4 ldf = phi_n_1_hat[getIdx(i + (int4)(1, 1, 0, 0))];
    float4 lub = phi_n_1_hat[getIdx(i + (int4)(1, 0, 1, 0))];
    float4 luf = phi_n_1_hat[getIdx(i + (int4)(1, 0, 0, 0))];
    float4 rdb = phi_n_1_hat[getIdx(i + (int4)(0, 1, 1, 0))];
    float4 rdf = phi_n_1_hat[getIdx(i + (int4)(0, 1, 0, 0))];
    float4 rub = phi_n_1_hat[getIdx(i + (int4)(0, 0, 1, 0))];
    float4 ruf = phi_n_1_hat[getIdx(i)];

    float4 phiMin = min(min(min(min(min(min(min(ldb, ldf), lub), luf), rdb), rdf), rub), ruf);
    float4 phiMax = max(max(max(max(max(max(max(ldb, ldf), lub), luf), rdb), rdf), rub), ruf);

//    float4 out = phi_n_1_hat[getIdx(idx)] + (.5f * (phi_n[getIdx(idx)] - phi_n_hat[getIdx(idx)]));
    float4 out = 1.5f * v - .5f * phi_n_hat[getIdx(idx)];
/*    bool border = (idx.x == 0 || idx.y == 0 || idx.z == 0 || idx.x == SIZE_X - 1 || idx.y == SIZE_Y - 1 || idx.z == SIZE_Z - 1);

    int4 c = (out >= phiMin) && (out <= phiMax);
    bool b = (c.x * c.y * c.z * c.w == 0);

    if(border) {
        out = phi_n_1_hat[getIdx(idx)];
    }
*/
    phi_n_1[getIdx(idx)] = clamp(out, phiMin, phiMax);

}

__kernel void divergence(
    __global const float4 *velocity,
    __global float *div)
{
    int4 idx = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);

    float4 vL = velocity[getIdx(idx + (int4)(-1, 0, 0, 0))];
    float4 vR = velocity[getIdx(idx + (int4)( 1, 0, 0, 0))];
    float4 vD = velocity[getIdx(idx + (int4)( 0,-1, 0, 0))];
    float4 vU = velocity[getIdx(idx + (int4)( 0, 1, 0, 0))];
    float4 vB = velocity[getIdx(idx + (int4)( 0, 0,-1, 0))];
    float4 vF = velocity[getIdx(idx + (int4)( 0, 0, 1, 0))];

    div[getIdx(idx)] = 0.5f * ((vR.x - vL.x) + (vU.y - vD.y) + (vF.z - vB.z));

}

__kernel void project(
    __global float4 *velocity,
    __global float *density,
    __global const float *pressure,
    float damp)
{
    int4 idx = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);

    float pL = pressure[getIdx(idx + (int4)(-1, 0, 0, 0))];
    float pR = pressure[getIdx(idx + (int4)( 1, 0, 0, 0))];
    float pD = pressure[getIdx(idx + (int4)( 0,-1, 0, 0))];
    float pU = pressure[getIdx(idx + (int4)( 0, 1, 0, 0))];
    float pB = pressure[getIdx(idx + (int4)( 0, 0,-1, 0))];
    float pF = pressure[getIdx(idx + (int4)( 0, 0, 1, 0))];

    float4 pG = 0.5f * (float4)(pR - pL, pU - pD, pF - pB, 0.0f);

    float4 v = velocity[getIdx(idx)] - pG;
    float4 mask;
    mask.x = (idx.x == 0 || idx.x == SIZE_X - 1) ? -1.f : 1.f;
    mask.y = (idx.y == 0 || idx.y == SIZE_Y - 1) ? -1.f : 1.f;
    mask.z = (idx.z == 0 || idx.z == SIZE_Z - 1) ? -1.f : 1.f;
    mask.w = damp;

    velocity[getIdx(idx)] = v * mask;
    density[getIdx(idx)] = v.w * mask.w;
}

__kernel void clear(
    __global float4 *buf0,
    __global float4 *buf1,
    __global float *buf2,
    __global float *buf3)
{
    int idx = getIdx((int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0));
    buf0[idx] = (float4)(0.0f);
    buf1[idx] = (float4)(0.0f);
    buf2[idx] = 0.0f;
    buf3[idx] = 0.0f;
}

// inspired by http://users.skynet.be/fquake/
__kernel void draw(
    __global const float *density,
    __write_only image2d_t out,
    const struct mat4 rot,
    float rxyscale,
    uint mip,
    float4 c0,
    float4 c1,
    float4 bg)
{
    int2 iDim = get_image_dim(out);
    if(get_global_id(0) >= iDim.x || get_global_id(1) >= iDim.y) return;

    int2 idx = (int2)(get_global_id(0), get_global_id(1));

    float4 raydir = rxyscale * (((float)(idx.x * 2 - iDim.x)) * rot.r0 - ((float)(idx.y * 2 - iDim.y)) * rot.r1);

    float4 eye = 4.f * rot.r2;
    raydir -= eye;

    float4 t1 = max((-eye - 1.f ) / raydir, (float4)(.0f));
    float4 t2 = max((-eye + 1.f ) / raydir, (float4)(.0f));

    float4 front = min(t1, t2);
    float4 back =  max(t1, t2);

    float tfront = max(front.x, max(front.y, front.z));
    float tback  = min(back.x,  min(back.y,  back.z ));

    if(tfront >= tback) //no intersection
    {
        write_imagef(out, (int2)(get_global_id(0), get_global_id(1)), bg);
        return;
    }

    float4 texf = 0.5f * (eye + tfront * raydir + 1);
    float4 texb = 0.5f * (eye + tback  * raydir + 1);

    float steps = floor(length(texf - texb) * (float)SIZE_X + 1.f);
    float4 texdir = (texb-texf)/steps;

    float4 pos;
    float m = 0.f;
    for (int i = 0; i < steps; i++)
    {
        pos = (float)SIZE_X * (texf + i*texdir);
        float s = (globalInterpolateReadF(density, pos));
        if(mip) m = max(m, s);
        else m += s * .25f;
    }

    float4 c = clamp(mix(c0, c1, m * .3333f/*smoothstep(0.f, 1.f, m * .333f)*/), (float4)(0.f), (float4)(1.f));

    write_imagef(out, (int2)(get_global_id(0), get_global_id(1)), c);

}

__kernel void rotateXCW(
    __global const float4 *x_in,
    __global float4 *x_out,
    __global float *density)
{

    int4 idx_in =  (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);
    int4 idx_out = (int4)(get_global_id(0), get_global_id(2), SIZE_Z - 1 - get_global_id(1), 0);

    float4 val = x_in[getIdx(idx_in)].xzyw;
    val.z = -val.z;

    x_out[getIdx(idx_out)] = val;
    density[getIdx(idx_out)] = val.w;
}

__kernel void rotateXCCW(
    __global const float4 *x_in,
    __global float4 *x_out,
    __global float *density)
{

    int4 idx_in  = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);
    int4 idx_out = (int4)(get_global_id(0), SIZE_Y - 1 - get_global_id(2), get_global_id(1), 0);

    float4 val = x_in[getIdx(idx_in)].xzyw;
    val.y = -val.y;

    x_out[getIdx(idx_out)] = val;
    density[getIdx(idx_out)] = val.w;
}

__kernel void rotateYCW(
    __global const float4 *x_in,
    __global float4 *x_out,
    __global float *density)
{
    __local float4 tile[ROTATION_GROUPSIZE][ROTATION_GROUPSIZE];

    int4 Gidx_in   = (int4)(get_global_id(0), get_global_id(2), get_global_id(1), 0);
    int2 Lidx_in  = (int2)(get_local_id(0), get_local_id(1));

    int4 Gidx_out  = (int4)((get_num_groups(1) - get_group_id(1) - 1) * ROTATION_GROUPSIZE + Lidx_in.x,
                            get_global_id(2),
                            get_group_id(0) * ROTATION_GROUPSIZE + Lidx_in.y,
                            0);
    int2 Lidx_out = (int2)(get_local_id(1), ROTATION_GROUPSIZE - 1 - get_local_id(0));

    float4 val = x_in[getIdx(Gidx_in)].zyxw;
    val.x = -val.x;
    tile[Lidx_in.x][Lidx_in.y] = val;

    barrier(CLK_LOCAL_MEM_FENCE);

    val = tile[Lidx_out.x][Lidx_out.y];
    x_out[getIdx(Gidx_out)] = val;
    density[getIdx(Gidx_out)] = val.w;
}

__kernel void rotateYCCW(
    __global const float4 *x_in,
    __global float4 *x_out,
    __global float *density)
{
    __local float4 tile[ROTATION_GROUPSIZE][ROTATION_GROUPSIZE];

    int4 Gidx_in   = (int4)(get_global_id(0), get_global_id(2), get_global_id(1), 0);
    int2 Lidx_in  = (int2)(get_local_id(0), get_local_id(1));

    int4 Gidx_out  = (int4)(get_group_id(1) * ROTATION_GROUPSIZE + Lidx_in.x,
                            get_global_id(2),
                            (get_num_groups(0) - get_group_id(0) - 1) * ROTATION_GROUPSIZE + Lidx_in.y,
                            0);
    int2 Lidx_out = (int2)(ROTATION_GROUPSIZE - 1 - get_local_id(1), get_local_id(0));

    float4 val = x_in[getIdx(Gidx_in)].zyxw;
    val.z = -val.z;
    tile[Lidx_in.x][Lidx_in.y] = val;

    barrier(CLK_LOCAL_MEM_FENCE);

    val = tile[Lidx_out.x][Lidx_out.y];
    x_out[getIdx(Gidx_out)] = val;
    density[getIdx(Gidx_out)] = val.w;
}

__kernel void rotateZCW(
    __global const float4 *x_in,
    __global float4 *x_out,
    __global float *density)
{
    __local float4 tile[ROTATION_GROUPSIZE][ROTATION_GROUPSIZE];

    int4 Gidx_in   = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);
    int2 Lidx_in  = (int2)(get_local_id(0), get_local_id(1));

    int4 Gidx_out  = (int4)(get_group_id(1) * ROTATION_GROUPSIZE + Lidx_in.x,
                           (get_num_groups(0) - get_group_id(0) - 1) * ROTATION_GROUPSIZE + Lidx_in.y,
                           get_global_id(2),
                           0);
    int2 Lidx_out = (int2)(ROTATION_GROUPSIZE - 1 - get_local_id(1), get_local_id(0));

    float4 val = x_in[getIdx(Gidx_in)].yxzw;
    val.x = -val.x;
    tile[Lidx_in.x][Lidx_in.y] = val;

    barrier(CLK_LOCAL_MEM_FENCE);

    val = tile[Lidx_out.x][Lidx_out.y];
    x_out[getIdx(Gidx_out)] = val;
    density[getIdx(Gidx_out)] = val.w;
}

__kernel void rotateZCCW(
    __global const float4 *x_in,
    __global float4 *x_out,
    __global float *density)
{
    __local float4 tile[ROTATION_GROUPSIZE][ROTATION_GROUPSIZE];

    int4 Gidx_in   = (int4)(get_global_id(0), get_global_id(1), get_global_id(2), 0);
    int2 Lidx_in  = (int2)(get_local_id(0), get_local_id(1));

    int4 Gidx_out  = (int4)((get_num_groups(1) - get_group_id(1) - 1) * ROTATION_GROUPSIZE + Lidx_in.x,
                           get_group_id(0) * ROTATION_GROUPSIZE + Lidx_in.y,
                           get_global_id(2),
                           0);
    int2 Lidx_out = (int2)(get_local_id(1), ROTATION_GROUPSIZE - 1 - get_local_id(0));

    float4 val = x_in[getIdx(Gidx_in)].yxzw;
    val.y = -val.y;
    tile[Lidx_in.x][Lidx_in.y] = val;

    barrier(CLK_LOCAL_MEM_FENCE);

    val = tile[Lidx_out.x][Lidx_out.y];
    x_out[getIdx(Gidx_out)] = val;
    density[getIdx(Gidx_out)] = val.w;
}

/*
__kernel void divergence(
    __global const float4 *velocity,
    __global float4 *div)
{
    int4 idx = (int4)(get_global_id(0) << 2, get_global_id(1), get_global_id(2), 0);
    float4 divergence;

    //if(idx.x >= SIZE_X) return;

    float4 vL, vR, vD, vU, vB, vF;

    vL.x = velocity[getIdx(idx + (int4)(-1, 0, 0, 0))].x;
    vR.x = velocity[getIdx(idx + (int4)( 1, 0, 0, 0))].x;
    vD.x = velocity[getIdx(idx + (int4)( 0,-1, 0, 0))].y;
    vU.x = velocity[getIdx(idx + (int4)( 0, 1, 0, 0))].y;
    vB.x = velocity[getIdx(idx + (int4)( 0, 0,-1, 0))].z;
    vF.x = velocity[getIdx(idx + (int4)( 0, 0, 1, 0))].z;

    vL.y = velocity[getIdx(idx + (int4)( 0, 0, 0, 0))].x;
    vR.y = velocity[getIdx(idx + (int4)( 2, 0, 0, 0))].x;
    vD.y = velocity[getIdx(idx + (int4)( 1,-1, 0, 0))].y;
    vU.y = velocity[getIdx(idx + (int4)( 1, 1, 0, 0))].y;
    vB.y = velocity[getIdx(idx + (int4)( 1, 0,-1, 0))].z;
    vF.y = velocity[getIdx(idx + (int4)( 1, 0, 1, 0))].z;

    vL.z = velocity[getIdx(idx + (int4)( 1, 0, 0, 0))].x;
    vR.z = velocity[getIdx(idx + (int4)( 3, 0, 0, 0))].x;
    vD.z = velocity[getIdx(idx + (int4)( 2,-1, 0, 0))].y;
    vU.z = velocity[getIdx(idx + (int4)( 2, 1, 0, 0))].y;
    vB.z = velocity[getIdx(idx + (int4)( 2, 0,-1, 0))].z;
    vF.z = velocity[getIdx(idx + (int4)( 2, 0, 1, 0))].z;

    vL.w = velocity[getIdx(idx + (int4)( 2, 0, 0, 0))].x;
    vR.w = velocity[getIdx(idx + (int4)( 4, 0, 0, 0))].x;
    vD.w = velocity[getIdx(idx + (int4)( 3,-1, 0, 0))].y;
    vU.w = velocity[getIdx(idx + (int4)( 3, 1, 0, 0))].y;
    vB.w = velocity[getIdx(idx + (int4)( 3, 0,-1, 0))].z;
    vF.w = velocity[getIdx(idx + (int4)( 3, 0, 1, 0))].z;

    divergence = 0.5f * ((vR - vL) + (vU - vD) + (vF - vB));

    idx.x >>= 2;

    div[getIdxJ(idx)] = divergence;
}
*/
