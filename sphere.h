#include <cglm/cglm.h>
#include <cglm/io.h>
#include <cglm/struct.h>
#include <cglm/struct/affine-pre.h>
#include <cglm/struct/affine.h>
#include <cglm/struct/cam.h>
#include <cglm/struct/clipspace/persp_rh_zo.h>
#include <cglm/struct/mat4.h>
#include <cglm/util.h>
#include <includes/roz_array.h>

typedef uint32_t u32;
typedef float f32;

vec3s computeFaceNormal(float x1, float y1, float z1,  // v1
                                             float x2, float y2, float z2,  // v2
                                             float x3, float y3, float z3)  // v3
{
    const float EPSILON = 0.000001f;
    
    vec3s normal;
    float nx, ny, nz;

    // find 2 edge vectors: v1-v2, v1-v3
    float ex1 = x2 - x1;
    float ey1 = y2 - y1;
    float ez1 = z2 - z1;
    float ex2 = x3 - x1;
    float ey2 = y3 - y1;
    float ez2 = z3 - z1;

    // cross product: e1 x e2
    nx = ey1 * ez2 - ez1 * ey2;
    ny = ez1 * ex2 - ex1 * ez2;
    nz = ex1 * ey2 - ey1 * ex2;

    // normalize only if the length is > 0
    float length = sqrtf(nx * nx + ny * ny + nz * nz);
    if(length > EPSILON)
    {
        // normalize
        float lengthInv = 1.0f / length;
        normal.x = nx * lengthInv;
        normal.y = ny * lengthInv;
        normal.z = nz * lengthInv;
    }

    return normal;
}
void buildInterleavedVertices(
    Array *interleavedVertices,
    Array vertices,
    Array normals,
    Array texCoords
    )
{

    typedef struct {
      float pos[3];
      float norm[3];
      float texCoord[2];
    } SphereVertex;
    for(int i = 0; i < vertices.count; i++)
    {
      SphereVertex v;
      arr_get_copy(&vertices, i, &v.pos);
      arr_get_copy(&normals, i, &v.norm);
      arr_get_copy(&texCoords, i, &v.texCoord);
      arr_push(interleavedVertices, &v);
    }
}
void buildSphere(
    Array *interleavedVertices,
    Array *indices,
    u32 sectorCount,
    u32 stackCount,
    f32 radius
    )
{
    Array vertices = arr_create(sizeof(f32) * 3);
    Array texCoords = arr_create(sizeof(f32) * 2);
    Array normals = arr_create(sizeof(f32) * 3);
    const float PI = acos(-1.0f);

    // tmp vertex definition (x,y,z,s,t)
    typedef struct
    {
        float x, y, z, s, t;
    } Vertex;

    Array tempVerts = arr_create(sizeof(Vertex));

    float sectorStep = 2 * PI / sectorCount;
    float stackStep = PI / stackCount;
    float sectorAngle, stackAngle;

    // compute all vertices first, each vertex contains (x,y,z,s,t) except normal
    for(int i = 0; i <= stackCount; ++i)
    {
        stackAngle = PI / 2 - i * stackStep;        // starting from pi/2 to -pi/2
        float xy = radius * cosf(stackAngle);       // r * cos(u)
        float z = radius * sinf(stackAngle);        // r * sin(u)

        // add (sectorCount+1) vertices per stack
        // the first and last vertices have same position and normal, but different tex coords
        for(int j = 0; j <= sectorCount; ++j)
        {
            sectorAngle = j * sectorStep;           // starting from 0 to 2pi

            Vertex vertex;
            vertex.x = xy * cosf(sectorAngle);      // x = r * cos(u) * cos(v)
            vertex.y = xy * sinf(sectorAngle);      // y = r * cos(u) * sin(v)
            vertex.z = z;                           // z = r * sin(u)
            vertex.s = (float)j/sectorCount;        // s
            vertex.t = (float)i/stackCount;         // t
            arr_push(&tempVerts, &vertex);
        }
    }

    Vertex v1, v2, v3, v4;                          // 4 vertex positions and tex coords
    int i, j, k, vi1, vi2;
    int index = 0;                                  // index for vertex
    for(i = 0; i < stackCount; ++i)
    {
        vi1 = i * (sectorCount + 1);                // index of tmpVertices
        vi2 = (i + 1) * (sectorCount + 1);

        for(j = 0; j < sectorCount; ++j, ++vi1, ++vi2)
        {
            // get 4 vertices per sector
            //  v1--v3
            //  |    |
            //  v2--v4
            arr_get_copy(&tempVerts, vi1, &v1);
            arr_get_copy(&tempVerts, vi2, &v2);
            arr_get_copy(&tempVerts, vi1 + 1, &v3);
            arr_get_copy(&tempVerts, vi2 + 1, &v4);

            // if 1st stack and last stack, store only 1 triangle per sector
            // otherwise, store 2 triangles (quad) per sector
            if(i == 0) // a triangle for first stack ==========================
            {
                // put a triangle
                arr_push(&vertices, &v1);
                arr_push(&vertices, &v2);
                arr_push(&vertices, &v4);

                // put tex coords of triangle
                arr_push(&texCoords, &v1.s);
                arr_push(&texCoords, &v1.s);
                arr_push(&texCoords, &v1.s);

                // put normal
                vec3s norm = computeFaceNormal(v1.x,v1.y,v1.z, v2.x,v2.y,v2.z, v4.x,v4.y,v4.z);
                for(k = 0; k < 3; ++k)  // same normals for 3 vertices
                {
                  arr_push(&normals, &norm);
                }

                // put indices of 1 triangle
                u32 first = index + 1;
                u32 second = index + 2;
                arr_push(indices, &index);
                arr_push(indices, &first);
                arr_push(indices, &second);

                index += 3;     // for next
            }
            else if(i == (stackCount-1)) // a triangle for last stack =========
            {
                // put a triangle
                arr_push(&vertices, &v1);
                arr_push(&vertices, &v2);
                arr_push(&vertices, &v3);

                // put tex coords of triangle
                arr_push(&texCoords, &v1.s);
                arr_push(&texCoords, &v2.s);
                arr_push(&texCoords, &v3.s);

                // put normal
                vec3s norm = computeFaceNormal(v1.x,v1.y,v1.z, v2.x,v2.y,v2.z, v3.x,v3.y,v3.z);
                for(k = 0; k < 3; ++k)  // same normals for 3 vertices
                {
                  arr_push(&normals, &norm);
                }

                u32 first = index + 1;
                u32 second = index + 2;
                // put indices of 1 triangle
                arr_push(indices, &first);
                arr_push(indices, &second);

                index += 3;     // for next
            }
            else // 2 triangles for others ====================================
            {
                // put quad vertices: v1-v2-v3-v4
                arr_push(&vertices, &v1);
                arr_push(&vertices, &v2);
                arr_push(&vertices, &v3);
                arr_push(&vertices, &v4);

                // put tex coords of quad
                arr_push(&texCoords, &v1.s);
                arr_push(&texCoords, &v2.s);
                arr_push(&texCoords, &v3.s);
                arr_push(&texCoords, &v4.s);

                // put normal
                vec3s n = computeFaceNormal(v1.x,v1.y,v1.z, v2.x,v2.y,v2.z, v3.x,v3.y,v3.z);
                for(k = 0; k < 4; ++k)  // same normals for 4 vertices
                {
                  arr_push(&normals, &n);
                }

                u32 first = index + 1;
                u32 second = index + 2;
                u32 third = index + 3;
                // put indices of quad (2 triangles)
                arr_push(indices, &index);
                arr_push(indices, &first);
                arr_push(indices, &second);
                arr_push(indices, &second);
                arr_push(indices, &first);
                arr_push(indices, &third);

                index += 4;     // for next
            }
        }
    }

    // generate interleaved vertex array as well
    buildInterleavedVertices(
        interleavedVertices,
        vertices,
        normals,
        texCoords
    );
    arr_free(&vertices);
    arr_free(&normals);
    arr_free(&texCoords);
}
