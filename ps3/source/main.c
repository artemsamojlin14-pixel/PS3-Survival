#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <io/pad.h>
#include <tiny3d.h>

#define WORLD_LIMIT 48.0f

static float player_x = 0.0f;
static float player_z = 8.0f;
static float yaw = 0.0f;
static float pitch = 0.0f;

static float clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void vertex(float x, float y, float z, u32 color)
{
    tiny3d_VertexPos(x, y, z);
    tiny3d_VertexColor(color);
}

static void box(float x, float y, float z, float sx, float sy, float sz, u32 color)
{
    float x0=x-sx*0.5f, x1=x+sx*0.5f;
    float y0=y, y1=y+sy;
    float z0=z-sz*0.5f, z1=z+sz*0.5f;

    tiny3d_SetPolygon(TINY3D_QUADS);
    vertex(x0,y0,z1,color); vertex(x1,y0,z1,color); vertex(x1,y1,z1,color); vertex(x0,y1,z1,color);
    vertex(x1,y0,z0,color); vertex(x0,y0,z0,color); vertex(x0,y1,z0,color); vertex(x1,y1,z0,color);
    vertex(x0,y0,z0,color); vertex(x0,y0,z1,color); vertex(x0,y1,z1,color); vertex(x0,y1,z0,color);
    vertex(x1,y0,z1,color); vertex(x1,y0,z0,color); vertex(x1,y1,z0,color); vertex(x1,y1,z1,color);
    vertex(x0,y1,z1,color); vertex(x1,y1,z1,color); vertex(x1,y1,z0,color); vertex(x0,y1,z0,color);
    vertex(x0,y0,z0,color); vertex(x1,y0,z0,color); vertex(x1,y0,z1,color); vertex(x0,y0,z1,color);
    tiny3d_End();
}

static void pyramid(float x, float y, float z, float radius, float height, u32 color)
{
    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    vertex(x-radius,y,z-radius,color); vertex(x+radius,y,z-radius,color); vertex(x,y+height,z,color);
    vertex(x+radius,y,z-radius,color); vertex(x+radius,y,z+radius,color); vertex(x,y+height,z,color);
    vertex(x+radius,y,z+radius,color); vertex(x-radius,y,z+radius,color); vertex(x,y+height,z,color);
    vertex(x-radius,y,z+radius,color); vertex(x-radius,y,z-radius,color); vertex(x,y+height,z,color);
    tiny3d_End();
}

static unsigned int hash_xy(int x, int z)
{
    unsigned int n = (unsigned int)(x * 374761393u + z * 668265263u);
    n = (n ^ (n >> 13)) * 1274126177u;
    return n ^ (n >> 16);
}

static void draw_ground(void)
{
    int x, z;
    for (x=-12; x<12; ++x) {
        for (z=-12; z<12; ++z) {
            u32 c = ((x+z)&1) ? 0xff293c25 : 0xff30452a;
            float x0=(float)x*4.0f, z0=(float)z*4.0f;
            tiny3d_SetPolygon(TINY3D_QUADS);
            vertex(x0,0,z0,c); vertex(x0+4,0,z0,c);
            vertex(x0+4,0,z0+4,c); vertex(x0,0,z0+4,c);
            tiny3d_End();
        }
    }
}

static void draw_forest(void)
{
    int gx, gz;
    for (gx=-9; gx<=9; ++gx) {
        for (gz=-9; gz<=9; ++gz) {
            unsigned int h=hash_xy(gx,gz);
            float x=(float)gx*4.6f + (float)(h&255u)/255.0f*1.7f;
            float z=(float)gz*4.6f + (float)((h>>8)&255u)/255.0f*1.7f;
            float trunk=0.28f + (float)((h>>16)&31u)/160.0f;
            if ((h%5u)==0u || (x-player_x)*(x-player_x)+(z-player_z)*(z-player_z)<18.0f)
                continue;
            box(x,0.0f,z,trunk,3.8f,trunk,0xff493324);
            pyramid(x,2.4f,z,1.45f,3.1f,0xff23452a);
            pyramid(x,3.55f,z,1.15f,2.8f,0xff2d5932);
            pyramid(x,4.55f,z,0.82f,2.2f,0xff37643a);
        }
    }
}

static void draw_rocks(void)
{
    int i;
    for (i=0;i<18;i++) {
        float x=(float)((i*17)%47)-23.0f;
        float z=(float)((i*29)%51)-25.0f;
        if ((x-player_x)*(x-player_x)+(z-player_z)*(z-player_z)<9.0f) continue;
        box(x,0.0f,z,0.8f+(i%3)*0.25f,0.45f+(i%4)*0.12f,0.75f,0xff555a52);
    }
}

static void update_player(const padData *pad)
{
    float lx=((float)pad->ANA_L_H-128.0f)/127.0f;
    float ly=((float)pad->ANA_L_V-128.0f)/127.0f;
    float rx=((float)pad->ANA_R_H-128.0f)/127.0f;
    float ry=((float)pad->ANA_R_V-128.0f)/127.0f;
    float forward, strafe, speed=0.105f;
    const float dead=0.16f;

    if (fabsf(lx)<dead) lx=0.0f;
    if (fabsf(ly)<dead) ly=0.0f;
    if (fabsf(rx)<dead) rx=0.0f;
    if (fabsf(ry)<dead) ry=0.0f;

    yaw += rx*0.035f;
    pitch = clampf(pitch-ry*0.018f,-0.65f,0.65f);
    forward = -ly;
    strafe = lx;
    player_x += (sinf(yaw)*forward + cosf(yaw)*strafe)*speed;
    player_z += (-cosf(yaw)*forward + sinf(yaw)*strafe)*speed;
    player_x=clampf(player_x,-WORLD_LIMIT,WORLD_LIMIT);
    player_z=clampf(player_z,-WORLD_LIMIT,WORLD_LIMIT);
}

int main(int argc, const char *argv[])
{
    padInfo padinfo;
    padData pad;
    MATRIX projection, view;
    VECTOR eye, target, up;
    int i;

    (void)argc; (void)argv;
    ioPadInit(7);
    if (tiny3d_Init(TINY3D_Z16 | 4*1024*1024) != TINY3D_OK) return 1;

    projection=MatrixProjPerspective(68.0f, 16.0f/9.0f, 0.1f, 180.0f);
    tiny3d_SetLightsOff();
    tiny3d_SetAmbientLight(0.75f,0.75f,0.75f);

    for (;;) {
        ioPadGetInfo(&padinfo);
        memset(&pad,0,sizeof(pad));
        for (i=0;i<MAX_PADS;i++) {
            if (padinfo.status[i]) {
                ioPadGetData(i,&pad);
                break;
            }
        }
        if (pad.BTN_START) break;
        update_player(&pad);

        eye.x=player_x; eye.y=1.68f; eye.z=player_z;
        target.x=player_x+sinf(yaw)*cosf(pitch);
        target.y=1.68f+sinf(pitch);
        target.z=player_z-cosf(yaw)*cosf(pitch);
        up.x=0.0f; up.y=1.0f; up.z=0.0f;
        view=MakeLookAtMatrix(eye,target,up);

        tiny3d_Clear(0xff8296a0,TINY3D_CLEAR_ALL);
        tiny3d_Project3D();
        tiny3d_SetProjectionMatrix(&projection);
        tiny3d_SetMatrixModelView(&view);
        draw_ground();
        draw_rocks();
        draw_forest();
        tiny3d_Flip();
    }
    tiny3d_Exit();
    return 0;
}
