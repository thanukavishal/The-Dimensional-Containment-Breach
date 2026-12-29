#include "JungleEnvironment.h"
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace {
constexpr float PI = 3.14159265f;
float randomValue(int seed) {
    uint32_t h=uint32_t(seed)*747796405u+2891336453u;
    h=((h>>((h>>28)+4))^h)*277803737u;
    return float((h^(h>>22))&65535)/65535.0f;
}
float noise(float x,float y) {
    int ix=int(std::floor(x)),iy=int(std::floor(y));
    float u=x-ix,v=y-iy; u=u*u*(3-2*u); v=v*v*(3-2*v);
    float a=randomValue(ix*157+iy*313),b=randomValue((ix+1)*157+iy*313);
    float c=randomValue(ix*157+(iy+1)*313),d=randomValue((ix+1)*157+(iy+1)*313);
    return (a+(b-a)*u)*(1-v)+(c+(d-c)*u)*v;
}
float tileNoise(float u,float v,int cells,int seed) {
    float x=u*cells,y=v*cells;
    int ix=int(std::floor(x)),iy=int(std::floor(y));
    float tx=x-ix,ty=y-iy; tx=tx*tx*(3-2*tx); ty=ty*ty*(3-2*ty);
    auto sample=[&](int sx,int sy) {return randomValue((sx%cells)*157+(sy%cells)*313+seed);};
    float a=sample(ix,iy),b=sample(ix+1,iy),c=sample(ix,iy+1),d=sample(ix+1,iy+1);
    return (a+(b-a)*tx)*(1-ty)+(c+(d-c)*tx)*ty;
}
GLuint surfaceTexture(int type) {
    constexpr int size=256;
    std::vector<unsigned char> pixels(size*size*3);
    for(int y=0;y<size;++y) for(int x=0;x<size;++x) {
        // Periodic coordinates avoid visible seams when these small detail maps repeat.
        float u=float(x)/size,v=float(y)/size;
        float grain=randomValue(x+y*size+type*171);
        float coarse=0.48f*tileNoise(u,v,4,type*391)+0.27f*tileNoise(u,v,8,type*73)
            +0.16f*tileNoise(u,v,16,type*31)+0.09f*tileNoise(u,v,32,type*97);
        float shade=0.60f+0.52f*coarse+0.12f*(grain-0.5f);
        float r,g,b;
        if(type==0) { r=95*shade; g=83*shade; b=57*shade; }
        else if(type==1) {
            float grooves=std::pow(std::fabs(std::sin(2*PI*u*17+2.0f*tileNoise(u,v,8,713))),8.0f);
            shade*=0.76f+0.24f*grooves; r=112*shade; g=86*shade; b=58*shade;
        } else { r=132*shade; g=137*shade; b=123*shade; }
        int i=(y*size+x)*3; pixels[i]=static_cast<unsigned char>(r); pixels[i+1]=static_cast<unsigned char>(g); pixels[i+2]=static_cast<unsigned char>(b);
    }
    GLuint texture=0; glGenTextures(1,&texture); glBindTexture(GL_TEXTURE_2D,texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    gluBuild2DMipmaps(GL_TEXTURE_2D,GL_RGB,size,size,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    return texture;
}
void branch(Mesh& mesh,float ax,float ay,float az,float bx,float by,float bz,float base,float tip) {
    float dx=bx-ax,dy=by-ay,dz=bz-az;
    float length=std::sqrt(dx*dx+dy*dy+dz*dz); dx/=length; dy/=length; dz/=length;
    float ux=dy,uy=-dx,uz=0;
    float ul=std::hypot(ux,uy); if(ul<0.01f){ ux=1;uy=0;ul=1; } ux/=ul;uy/=ul;
    float vx=dy*uz-dz*uy,vy=dz*ux-dx*uz,vz=dx*uy-dy*ux;
    int start=int(mesh.vertices.size());
    for(int end=0;end<2;++end) for(int i=0;i<=10;++i) {
        float angle=i*2*PI/10, radius=(end?tip:base)*(1+0.07f*std::sin(i*4.3f));
        float ox=radius*(ux*std::cos(angle)+vx*std::sin(angle));
        float oy=radius*(uy*std::cos(angle)+vy*std::sin(angle));
        float oz=radius*(uz*std::cos(angle)+vz*std::sin(angle));
        mesh.addVertex((end?bx:ax)+ox,(end?by:ay)+oy,(end?bz:az)+oz,i/10.0f,end*length*0.55f);
    }
    for(int i=0;i<10;++i) mesh.addFace({start+i,start+i+1,start+i+12,start+i+11});
}
Mesh organicMesh(int seed,bool faceted) {
    Mesh mesh; const int sides=faceted?9:13,rings=faceted?4:6;
    mesh.addVertex(0,1,0,0.5f,1);
    for(int ring=1;ring<rings;++ring) for(int side=0;side<sides;++side) {
        float theta=ring*PI/rings,angle=side*2*PI/sides;
        float radius=1+(randomValue(seed+side*17+ring*139)-0.5f)*(faceted?0.48f:0.30f);
        float x=std::sin(theta)*std::cos(angle)*radius;
        float z=std::sin(theta)*std::sin(angle)*radius;
        mesh.addVertex(x,std::cos(theta)*radius,z,x*0.6f,z*0.6f);
    }
    int bottom=int(mesh.vertices.size()); mesh.addVertex(0,-1,0,0.5f,0);
    for(int side=0;side<sides;++side) {
        int next=(side+1)%sides;
        mesh.addFace({0,1+next,1+side});
        for(int ring=0;ring<rings-2;++ring) {
            int a=1+ring*sides+side,b=1+ring*sides+next,c=a+sides,d=b+sides;
            mesh.addFace({a,b,c}); mesh.addFace({b,d,c});
        }
        mesh.addFace({bottom,1+(rings-2)*sides+side,1+(rings-2)*sides+next});
    }
    if(faceted) {
        Mesh flat;
        for(const auto& face:mesh.faces) {
            int start=int(flat.vertices.size());
            for(int index:face.indices) flat.vertices.push_back(mesh.vertices[index]);
            flat.addFace({start,start+1,start+2});
        }
        flat.computeNormals(); return flat;
    }
    mesh.computeNormals(); return mesh;
}
void material(float r, float g, float b, GLuint texture = 0) {
    GLfloat diffuse[] = {r, g, b, 1};
    GLfloat specular[] = {0.06f, 0.06f, 0.06f, 1};
    GLfloat emission[] = {0, 0, 0, 1};
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 8);
    if (texture) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texture); }
    else glDisable(GL_TEXTURE_2D);
}
}

void JungleEnvironment::init() {
    trees.clear(); boulders.clear();
    for(GLuint& list:staticLists) { if(list) glDeleteLists(list,1); list=0; }
    for(GLuint texture:{soilTexture,barkTexture,rockTexture}) if(texture) glDeleteTextures(1,&texture);
    box = Mesh::createCube(1);
    ground=Mesh(); cliffs=Mesh();
    soilTexture=surfaceTexture(0); barkTexture=surfaceTexture(1); rockTexture=surfaceTexture(2);
    arch = Mesh::createArch(2.0f, 2.55f, 0.65f, 24);
    // One triangulated heightfield: the trail and puzzle pads blend into low side banks.
    constexpr int cells=96;
    for(int z=0;z<=cells;++z) for(int x=0;x<=cells;++x) {
        float px=-36+x*0.75f,pz=-36+z*0.75f;
        ground.addVertex(px,JungleTerrain::height(px,pz),pz,px*0.38f,pz*0.38f);
    }
    for(int z=0;z<cells;++z) for(int x=0;x<cells;++x) {
        int a=z*(cells+1)+x,b=a+1,c=a+cells+1,d=c+1;
        ground.addFace({a,c,b}); ground.addFace({b,c,d});
    }
    ground.computeNormals();
    // A continuous irregular cliff apron shares its inner edge with boundary collision.
    constexpr int segments=112;
    for(int ring=0;ring<4;++ring) for(int i=0;i<=segments;++i) {
        float angle=i*2*PI/segments;
        float inner=JungleTerrain::boundaryRadius(angle);
        float radius=inner+(ring==0?0:(ring==1?0.7f:(ring==2?3.4f:9.0f)));
        float peak=6.8f+2.2f*std::sin(angle*3+1)+1.0f*std::sin(angle*11);
        float y=ring==0?-0.3f:(ring==1?peak*0.43f:(ring==2?peak:peak*0.35f));
        cliffs.addVertex(radius*std::cos(angle),y,3+radius*std::sin(angle),i*0.37f,ring*1.3f);
    }
    for(int ring=0;ring<3;++ring) for(int i=0;i<segments;++i) {
        int a=ring*(segments+1)+i,b=a+1,c=a+segments+1,d=c+1;
        cliffs.addFace({a,b,c}); cliffs.addFace({b,d,c});
    }
    Mesh cliffFacets;
    for(const auto& face:cliffs.faces) {
        int start=int(cliffFacets.vertices.size());
        for(int index:face.indices) cliffFacets.vertices.push_back(cliffs.vertices[index]);
        cliffFacets.addFace({start,start+1,start+2});
    }
    cliffs=cliffFacets; cliffs.computeNormals();
    paving=organicMesh(717,true);
    for(int variant=0;variant<4;++variant) {
        rocks[variant]=organicMesh(variant*67+31,true);
        crowns[variant]=organicMesh(variant*37+81,false);
        Mesh& trunk=trunks[variant]; trunk=Mesh();
        float lean=(variant-1.5f)*0.15f;
        branch(trunk,0,0,0,lean,2.2f,0.10f,0.55f,0.34f);
        branch(trunk,lean,2.1f,0.1f,lean*2,4.4f,-0.12f,0.35f,0.23f);
        branch(trunk,lean*2,4.3f,-0.12f,lean*2.7f,6.7f,0.2f,0.24f,0.08f);
        for(int root=0;root<5;++root) {
            float a=root*2*PI/5+variant;
            branch(trunk,0,0.45f,0,std::cos(a)*1.2f,0.03f,std::sin(a)*1.2f,0.27f,0.04f);
        }
        for(int limb=0;limb<4;++limb) {
            float a=limb*2.4f+variant,y=3.8f+limb*0.48f;
            float ex=std::cos(a)*1.6f,ez=std::sin(a)*1.6f;
            branch(trunk,lean*2,y,0,ex,y+1.1f,ez,0.18f,0.07f);
            branch(trunk,ex,y+1.1f,ez,ex*1.5f,y+1.8f,ez*1.2f,0.08f,0.02f);
        }
        trunk.computeNormals();
    }
    // Deterministic placement; a broad central approach stays clear.
    for (int i = 0; i < 82; ++i) {
        float x = -22.0f + float((i * 137 + 19) % 440) / 10.0f;
        float z = -18.0f + float((i * 97 + 31) % 420) / 10.0f;
        if (std::fabs(x) < 4.5f || (std::fabs(x) < 12.0f && z < -6.0f)) continue;
        if (x*x + (z-3)*(z-3) > 24*24) continue;
        if(!JungleTerrain::insideBoundary(x,z,2.5f)) continue;
        trees.push_back({x,z,0.82f+randomValue(i+11)*0.65f,randomValue(i+91)*360,i%4});
    }
    for(int i=0;i<58;++i) {
        float a=i*2*PI/58+0.06f*std::sin(float(i)*5);
        float r=JungleTerrain::boundaryRadius(a)+0.65f+randomValue(i+921)*1.4f;
        float size=0.9f+randomValue(i+419)*1.4f;
        boulders.push_back({r*std::cos(a),3+r*std::sin(a),size,0.7f+randomValue(i+73)*1.8f,size*0.8f,randomValue(i+815)*360,i%4});
    }
    std::vector<JungleVegetation::Anchor> anchors;
    for(const auto& tree:trees)
        anchors.push_back({tree.x,JungleTerrain::height(tree.x,tree.z)+tree.size*6.5f,tree.z,tree.size});
    undergrowth.init(anchors);
}

bool JungleEnvironment::isPositionValid(float x, float z, float radius) const {
    if (!JungleTerrain::insideBoundary(x,z,radius+0.12f)) return false;
    // The facade is a scene boundary, including its doorway. E performs the crossing.
    if (z < -8.9f + radius) return false;
    // Puzzle pedestal and clue stela, expanded by the camera radius.
    if (x>2.3f-radius && x<5.7f+radius && z>-7.85f-radius && z<-6.75f+radius) return false;
    if (x>-5.15f-radius && x<-2.05f+radius && z>-3.275f-radius && z<-2.725f+radius) return false;
    for (const auto& tree : trees) {
        float dx = x-tree.x, dz = z-tree.z;
        float clearance = radius + 0.62f*tree.size;
        if (dx*dx + dz*dz < clearance*clearance) return false;
    }
    for(const auto& rock:boulders) {
        float angle=rock.yaw*PI/180,px=x-rock.x,pz=z-rock.z;
        float dx=(px*std::cos(angle)-pz*std::sin(angle))/(rock.sx+radius);
        float dz=(px*std::sin(angle)+pz*std::cos(angle))/(rock.sz+radius);
        if(dx*dx+dz*dz<1) return false;
    }
    return true;
}

void JungleEnvironment::drawLandscape(MeshRenderer& renderer,const TempleTextures& tex,bool wireframe) const {
    material(1,1,1,wireframe?0:soilTexture);
    glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE); glEnable(GL_COLOR_MATERIAL);
    glBegin(GL_TRIANGLES);
    for(const auto& face:ground.faces) for(int index:face.indices) {
        const Vertex& v=ground.vertices[index]; const Normal& n=ground.normals[index];
        float trail=1-JungleTerrain::smooth(1.5f,3.8f,std::fabs(v.x-JungleTerrain::pathCenter(v.z)));
        float patch=noise(v.x*0.48f,v.z*0.48f);
        float shade=0.76f+0.22f*noise(v.x*2,v.z*2);
        glColor3f((0.48f+trail*0.5f+patch*0.08f)*shade,(0.78f+trail*0.12f)*shade,(0.45f+trail*0.28f)*shade);
        glNormal3f(n.nx,n.ny,n.nz); glTexCoord2f(v.u,v.v); glVertex3f(v.x,v.y,v.z);
    }
    glEnd();
    if(!wireframe) glBindTexture(GL_TEXTURE_2D,rockTexture);
    glBegin(GL_TRIANGLES);
    for(const auto& face:cliffs.faces) for(int index:face.indices) {
        const Vertex& v=cliffs.vertices[index]; const Normal& n=cliffs.normals[index];
        float moss=1-JungleTerrain::smooth(0.2f,3.5f,v.y);
        float shade=0.78f+0.19f*noise(v.x*0.5f,v.z*0.5f);
        glColor3f((0.82f-0.28f*moss)*shade,(0.83f-0.08f*moss)*shade,(0.73f-0.27f*moss)*shade);
        glNormal3f(n.nx,n.ny,n.nz); glTexCoord2f(v.u,v.v); glVertex3f(v.x,v.y,v.z);
    }
    glEnd(); glDisable(GL_COLOR_MATERIAL);
    auto instance=[&](const Mesh& mesh,float x,float y,float z,float sx,float sy,float sz,float yaw) {
        glPushMatrix(); glTranslatef(x,y,z); glRotatef(yaw,0,1,0); glScalef(sx,sy,sz);
        renderer.renderSolid(mesh); glPopMatrix();
    };
    for(const auto& b:boulders) {
        material(0.75f,0.78f,0.66f,wireframe?0:rockTexture);
        instance(rocks[b.variant],b.x,JungleTerrain::height(b.x,b.z)+b.sy*0.40f,b.z,b.sx,b.sy,b.sz,b.yaw);
    }
    for (const auto& tree : trees) {
        glPushMatrix(); glTranslatef(tree.x,JungleTerrain::height(tree.x,tree.z),tree.z);
        glRotatef(tree.yaw,0,1,0); glScalef(tree.size,tree.size,tree.size);
        material(0.80f,0.75f,0.63f,wireframe?0:barkTexture); renderer.renderSolid(trunks[tree.variant]);
        // Asymmetric flattened crowns with exposed branching below, rather than round balls.
        for(int lobe=0;lobe<7;++lobe) {
            float a=lobe*2.4f+tree.variant;
            float spread=lobe==0?0:1.65f;
            float y=lobe==0?7.5f:5.9f+(lobe%3)*0.45f;
            material(0.12f+0.018f*(lobe%3),0.27f+0.025f*(lobe%4),0.08f+0.012f*(lobe%3));
            instance(crowns[(tree.variant+lobe)%4],std::cos(a)*spread,y,std::sin(a)*spread,1.85f,0.85f+(lobe%2)*0.25f,1.60f,a*180/PI);
        }
        glPopMatrix();
    }
    // Chipped, partly buried paving follows a slight bend, with uneven gaps and missing halves.
    material(0.60f,0.59f,0.46f,wireframe?0:tex.dais);
    for(int row=0;row<25;++row) {
        float z=18-row*1.08f;
        for(int side=-1;side<=1;side+=2) {
            int seed=row*3+side+71;
            if(row%7==3 && side<0) continue;
            float x=JungleTerrain::pathCenter(z)+side*0.58f+(randomValue(seed)-0.5f)*0.18f;
            instance(paving,x,0.015f,z,0.63f+randomValue(seed+17)*0.12f,0.09f,0.52f+randomValue(seed+37)*0.10f,(randomValue(seed+51)-0.5f)*16);
        }
    }
    // Low stones and leaf litter stay below walking clearance, off the readable central trail.
    for(int i=0;i<150;++i) {
        float x=-21+42*randomValue(i*3+900),z=-7+31*randomValue(i*7+501);
        if(std::fabs(x-JungleTerrain::pathCenter(z))<2 || !JungleTerrain::insideBoundary(x,z,2)) continue;
        float size=0.05f+randomValue(i+339)*0.16f;
        material(0.43f,0.45f,0.30f,wireframe?0:rockTexture);
        instance(rocks[i%4],x,JungleTerrain::height(x,z),z,size,0.05f,size*0.7f,i*71.0f);
    }
    undergrowth.draw();
}

void JungleEnvironment::draw(MeshRenderer& renderer, const TempleTextures& tex, bool wireframe, float doorOpening) const {
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glEnable(GL_NORMALIZE);
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
    // Cache static geometry separately for each mode; the animated entrance remains outside.
    GLuint& list=staticLists[wireframe?1:0];
    if(!list) {
        list=glGenLists(1);
        if(list) { glNewList(list,GL_COMPILE); drawLandscape(renderer,tex,wireframe); glEndList(); }
    }
    if(list) glCallList(list); else drawLandscape(renderer,tex,wireframe);
    auto cube = [&](float x, float y, float z, float sx, float sy, float sz) {
        glPushMatrix(); glTranslatef(x,y,z); glScalef(sx,sy,sz); renderer.renderSolid(box); glPopMatrix();
    };

    // Tiered temple facade with an actual open arch and a lifting stone door.
    material(0.68f,0.68f,0.51f,wireframe ? 0 : tex.wall);
    cube(-6,3.5f,-12,8,7,6); cube(6,3.5f,-12,8,7,6);
    cube(0,7.0f,-12,21,1.0f,6.8f);
    cube(0,8.0f,-13,17,1.0f,6); cube(0,9,-14,12,1,5);
    cube(0,5.6f,-12,4,2,6);
    material(0.78f,0.73f,0.52f,wireframe ? 0 : tex.dais);
    glPushMatrix(); glTranslatef(0,2.6f,-8.85f); renderer.renderSolid(arch); glPopMatrix();
    cube(-2.28f,1.3f,-8.85f,0.55f,2.6f,0.65f); cube(2.28f,1.3f,-8.85f,0.55f,2.6f,0.65f);
    material(0.015f,0.025f,0.02f); cube(0,2.4f,-9.5f,4,4.8f,0.1f);
    material(0.62f,0.58f,0.40f,wireframe ? 0 : tex.door);
    cube(0,2.3f+doorOpening*5,-9.05f,3.85f,4.6f,0.25f);
    // Leafy facade vines are part of the cached landscape, in front of this stonework.
    glPopAttrib();
}
