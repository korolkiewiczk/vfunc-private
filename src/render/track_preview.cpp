#include "render/track_preview.h"
#include "core/track.h"
#include <algorithm>
#include <array>
#include <limits>

namespace phase {
namespace {
struct Vertex { double x,y,z,r,g,b; };
double edge(const Vertex& a,const Vertex& b,double x,double y) {
    return (x-a.x)*(b.y-a.y)-(y-a.y)*(b.x-a.x);
}
}
const std::vector<std::uint8_t>& TrackPreview::render(unsigned level,const Mesh& mesh,
                                                     double period,double seconds,int width,int height) {
    const int rows=lowDetail_ ? 128 : 512, sides=lowDetail_ ? 12 : 32;
    if (cachedLevel_!=level) {
        cachedLevel_=level;
        positions_.resize((rows+1)*sides);
        normals_.resize(positions_.size());
        const double length=trackClosed(level) ? trackLength(level) : std::min(trackLength(level),160.0);
        Vec3 center{};
        for (int i=0;i<=rows;++i) center=center+trackCenter(level,length*i/rows,1)*(1.0/(rows+1));
        double radius=1;
        for (int i=0;i<=rows;++i) {
            const auto d=trackCenter(level,length*i/rows,1)-center;
            radius=std::max(radius,std::sqrt(dot(d,d)));
        }
        // Enlarge the tube for a legible thumbnail; retain the surface profile.
        for (int i=0;i<=rows;++i) {
            const double distance=length*i/rows;
            const auto frame=trackFrame(level,distance,1);
            const double cycles=trackClosed(level) ? std::max(1.0,std::floor(length/period+.5))*i/rows : distance/period;
            const double row=(cycles-std::floor(cycles))*mesh.along;
            const int a=static_cast<int>(row),b=std::min(a+1,mesh.along);
            const double mix=row-a;
            Vec3 sectionCenter{};
            for (int col=0;col<mesh.around;++col)
                sectionCenter=sectionCenter+(mesh.at(a,col)*(1-mix)+mesh.at(b,col)*mix)*(1.0/mesh.around);
            for (int j=0;j<sides;++j) {
                const double col=static_cast<double>(j)*mesh.around/sides;
                const int c=static_cast<int>(col);
                const auto vertex=[&](int column) { return mesh.at(a,column)*(1-mix)+mesh.at(b,column)*mix; };
                const auto radial=vertex(c)*(1-(col-c))+vertex(c+1)*(col-c)-sectionCenter;
                const double tube=trackClosed(level) ? .075 : .14;
                positions_[i*sides+j]=(frame.center-center)*(1/radius)+
                    (frame.right*radial.x+frame.down*radial.y)*tube;
            }
        }
        for (int i=0;i<=rows;++i) for (int j=0;j<sides;++j) {
            const int before=i ? i-1 : trackClosed(level) ? rows-1 : 0;
            const int after=i<rows ? i+1 : trackClosed(level) ? 1 : rows;
            const auto along=positions_[after*sides+j]-positions_[before*sides+j];
            const auto around=positions_[i*sides+(j+1)%sides]-positions_[i*sides+(j+sides-1)%sides];
            const auto normal=cross(around,along);
            normals_[i*sides+j]=dot(normal,normal)>1e-14 ? unit(normal) : Vec3{0,0,-1};
        }
    }
    const int w=std::max(1,width)*2,h=std::max(1,height)*2;
    std::vector<float> depth(w*h,std::numeric_limits<float>::max());
    std::vector<std::array<float,3>> colors(w*h,{10,14,30});
    std::vector<Vertex> vertices(positions_.size());
    const double yaw=seconds*.55+.6, pitch=-.35;
    const double cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
    const auto rotate=[&](Vec3 p) {
        const Vec3 v{cy*p.x+sy*p.z,p.y,-sy*p.x+cy*p.z};
        return Vec3{v.x,cp*v.y-sp*v.z,sp*v.y+cp*v.z};
    };
    const auto light=unit(Vec3{-.45,-.65,-1});
    const auto fill=unit(Vec3{.7,.3,-1});
    const auto halfway=unit(light+Vec3{0,0,-1});
    const double scale=std::min(w,h)*.42;
    for (std::size_t i=0;i<vertices.size();++i) {
        const auto p=rotate(positions_[i]),n=rotate(normals_[i]);
        const double diffuse=std::max(0.0,dot(n,light));
        double shine=std::max(0.0,dot(n,halfway));
        for (int power=0;power<5;++power) shine*=shine;
        const double specular=shine*.65;
        const double illumination=.24+.68*diffuse+.16*std::max(0.0,dot(n,fill));
        vertices[i]={w*.5+p.x*scale,h*.5+p.y*scale,p.z,
            std::min(255.0,225*illumination+255*specular),
            std::min(255.0,12*illumination+210*specular),
            std::min(255.0,18*illumination+195*specular)};
    }
    const auto triangle=[&](Vertex a,Vertex b,Vertex c) {
        const double area=edge(a,b,c.x,c.y);
        if (std::abs(area)<1e-10) return;
        const int x0=std::max(0,static_cast<int>(std::floor(std::min({a.x,b.x,c.x}))));
        const int x1=std::min(w-1,static_cast<int>(std::ceil(std::max({a.x,b.x,c.x}))));
        const int y0=std::max(0,static_cast<int>(std::floor(std::min({a.y,b.y,c.y}))));
        const int y1=std::min(h-1,static_cast<int>(std::ceil(std::max({a.y,b.y,c.y}))));
        for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
            const double u=edge(b,c,x+.5,y+.5)/area,v=edge(c,a,x+.5,y+.5)/area,t=1-u-v;
            if (u<0 || v<0 || t<0) continue;
            const double z=u*a.z+v*b.z+t*c.z;
            const int index=y*w+x;
            if (z>=depth[index]) continue;
            depth[index]=static_cast<float>(z);
            colors[index]={static_cast<float>(u*a.r+v*b.r+t*c.r),
                           static_cast<float>(u*a.g+v*b.g+t*c.g),
                           static_cast<float>(u*a.b+v*b.b+t*c.b)};
        }
    };
    for (int i=0;i<rows;++i) for (int j=0;j<sides;++j) {
        const int a=i*sides+j,b=i*sides+(j+1)%sides,c=b+sides,d=a+sides;
        triangle(vertices[a],vertices[b],vertices[c]);
        triangle(vertices[a],vertices[c],vertices[d]);
    }
    if (!trackClosed(level)) for (int row:{0,rows}) {
        Vertex cap{};
        for (int j=0;j<sides;++j) {
            const auto v=vertices[row*sides+j];
            cap.x+=v.x/sides; cap.y+=v.y/sides; cap.z+=v.z/sides;
        }
        cap.r=120; cap.g=9; cap.b=14;
        for (int j=0;j<sides;++j) {
            auto a=vertices[row*sides+j],b=vertices[row*sides+(j+1)%sides];
            a.r=b.r=cap.r; a.g=b.g=cap.g; a.b=b.b=cap.b;
            triangle(cap,a,b);
        }
    }
    pixels_.resize(width*height*4);
    for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
        const int out=(y*width+x)*4;
        for (int channel=0;channel<3;++channel) {
            double sum=0;
            for (int dy=0;dy<2;++dy) for (int dx=0;dx<2;++dx) sum+=colors[(y*2+dy)*w+x*2+dx][channel];
            pixels_[out+channel]=static_cast<std::uint8_t>(sum*.25);
        }
        pixels_[out+3]=255;
    }
    return pixels_;
}

void TrackPreview::drawIndexed(Canvas& canvas,unsigned level,const Mesh& mesh,double period,double seconds,int originX,int originY) {
    constexpr int w=36,h=24;
    const auto& pixels=render(level,mesh,period,seconds,w,h);
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        const int offset=(y*w+x)*4;
        const bool background=pixels[offset]==10 && pixels[offset+1]==14 && pixels[offset+2]==30;
        const int shade=std::clamp((static_cast<int>(pixels[offset])-16)*31/239,0,31);
        canvas.rect(originX+x,originY+y,1,1,background ? Panel : static_cast<Color>(PreviewRed+shade));
    }
}
}
