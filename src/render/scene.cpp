#include "render/scene.h"
#include "core/track.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace phase {
namespace {

constexpr float cameraLead = 4;
constexpr float centerX = 160;
constexpr float centerY = 95;
// The closest strip must cover the viewport corners even on narrow sections.
constexpr float nearZ = .12f;
constexpr float ribSpacing = 1.5f;
constexpr int visibleRibs = 24;

struct Section {
    const Vec3* front;
    const Vec3* back;
    float mix;
    Point center;

    Point vertex(int column) const {
        return {static_cast<float>(front[column].x + (back[column].x - front[column].x) * mix),
                static_cast<float>(front[column].y + (back[column].y - front[column].y) * mix)};
    }

    Point angle(float column) const {
        const int a = static_cast<int>(column);
        const float fraction = column - a;
        const Point start = vertex(a), end = vertex(a + 1);
        return {start.x + (end.x - start.x) * fraction, start.y + (end.y - start.y) * fraction};
    }
};

float angleColumn(double degrees) {
    // Surface coordinates use t=-pi..pi, with positive y down on screen.
    const float column = static_cast<float>(wrapAngle(270 - degrees) * surfaceSides / 360);
    return column < surfaceSides ? column : 0;
}

Section sectionAt(const Mesh& mesh, float distance, float period) {
    const float row = distance * mesh.along / period;
    const int whole = static_cast<int>(row);
    const int sample = whole % mesh.along;
    Section section{&mesh.at(sample, 0), &mesh.at(sample + 1, 0), row - whole, {}};
    for (int col = 0; col < mesh.around; ++col) {
        const auto point = section.vertex(col);
        section.center.x += point.x;
        section.center.y += point.y;
    }
    section.center.x /= mesh.around;
    section.center.y /= mesh.around;
    return section;
}

struct View {
    const Mesh& mesh;
    const float distance, period, focal;
    unsigned level;
    TrackFrame eye;
    mutable float cachedScale = -1;
    mutable TrackFrame cachedFrame{};

    Vec3 cameraPoint(Point world, float scale) const {
        if (cachedScale != scale) {
            cachedFrame = trackFrame(level, distance + focal / scale, period);
            cachedScale = scale;
        }
        const auto delta = cachedFrame.point(world.x,world.y) - eye.center;
        return {dot(delta,eye.right),dot(delta,eye.down),dot(delta,eye.forward)};
    }
    Point screen(Vec3 point) const {
        const double depth=std::max(.05,point.z);
        return {static_cast<float>(centerX+focal*point.x/depth),
                static_cast<float>(centerY+focal*point.y/depth)};
    }
    Point project(Point world, float scale) const { return screen(cameraPoint(world,scale)); }
    void quad(Canvas& canvas, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Color color) const {
        const Vec3 vertices[]={a,b,c,d};
        std::array<Vec3,8> clipped{};
        unsigned count=0;
        auto previous=d;
        for (auto current:vertices) {
            if ((previous.z>=.05)!=(current.z>=.05)) {
                const double t=(.05-previous.z)/(current.z-previous.z);
                clipped[count++]=previous+(current-previous)*t;
            }
            if (current.z>=.05) clipped[count++]=current;
            previous=current;
        }
        for (unsigned i=2;i<count;++i)
            canvas.triangle(screen(clipped[0]),screen(clipped[i-1]),screen(clipped[i]),color);
    }
    void line(Canvas& canvas,Vec3 a,Vec3 b,float thickness,Color color) const {
        if (a.z<.05 && b.z<.05) return;
        if (a.z<.05) a=a+(b-a)*((.05-a.z)/(b.z-a.z));
        if (b.z<.05) b=b+(a-b)*((.05-b.z)/(a.z-b.z));
        canvas.line(screen(a),screen(b),thickness,color);
    }
    void smoothQuad(Canvas& canvas,const std::array<Vec3,4>& points,
                    const std::array<float,4>& shades,Color base) const {
        struct Vertex { Vec3 point; float shade; };
        std::array<Vertex,8> clipped{};
        unsigned count=0;
        Vertex previous{points[3],shades[3]};
        for (unsigned i=0;i<4;++i) {
            const Vertex current{points[i],shades[i]};
            if ((previous.point.z>=.05)!=(current.point.z>=.05)) {
                const double t=(.05-previous.point.z)/(current.point.z-previous.point.z);
                clipped[count++]={previous.point+(current.point-previous.point)*t,
                                  static_cast<float>(previous.shade+(current.shade-previous.shade)*t)};
            }
            if (current.point.z>=.05) clipped[count++]=current;
            previous=current;
        }
        for (unsigned i=2;i<count;++i)
            canvas.smoothTriangle(screen(clipped[0].point),screen(clipped[i-1].point),screen(clipped[i].point),
                                  base,clipped[0].shade,clipped[i-1].shade,clipped[i].shade);
    }
};

constexpr Color wallColors[8][4] = {
    {Wall0, Wall1, Rib, Seam},
    {TealWall, TealPanel, TealRib, CyanDim},
    {PlumWall, PlumPanel, Purple, Violet},
    {BronzeWall, BronzePanel, BronzeRib, AmberDark},
    {IndigoWall, IndigoPanel, IndigoRib, Violet},
    {TealWall, TealPanel, TealRib, CyanDim},
    {PlumWall, PlumPanel, Purple, Violet},
    {BronzeWall, BronzePanel, BronzeRib, AmberDark}
};

// Direction toward an overhead light at the upper left and behind the camera.
// Nonzero components on all axes make both bends and twisted facets readable.
Color litColor(Color base, Point a, Point b, Point farA, float depth) {
    const double ex = b.x - a.x, ey = b.y - a.y;
    const double dx = farA.x - a.x, dy = farA.y - a.y;
    const Vec3 normal{-ey * depth, ex * depth, ey * dx - ex * dy};
    const double length = std::sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    const double diffuse = length > 1e-8 ? std::max(0.0, (-.45 * normal.x - .65 * normal.y - .61 * normal.z) / length) : 0;
    const unsigned shade = static_cast<unsigned>(std::clamp(.24 + .76 * diffuse, 0.0, 1.0) * 5 + .5);
    return static_cast<Color>(base + (shade + 1) * BaseCount);
}

void ring(Canvas&, const View&, const RingShape&, float, bool, bool);

void tunnel(Canvas& canvas, const View& view, const Game& game, const RingShapes& rings, DrawMode mode) {
    const auto& colors = wallColors[game.levelIndex() % 8];
    // Merge wall ribs and gates into a single far-to-near stream. A closer wall
    // must cover a distant ring, including its cyan gap markers, around bends.
    struct Slice { float z; int gate; bool rib; };
    std::array<Slice, visibleRibs + 2 + maxGates> slices{};
    unsigned count = 0;
    const int crossed = static_cast<int>((view.distance + nearZ) / ribSpacing);
    const float farZ = (crossed + visibleRibs) * ribSpacing - view.distance;
    slices[count++] = {nearZ, -1, false};
    for (int row = 1; row <= visibleRibs; ++row)
        slices[count++] = {(crossed + row) * ribSpacing - view.distance, -1, true};
    for (unsigned i = game.passed(); i < game.level().gateCount; ++i) {
        const float z = cameraLead + static_cast<float>((game.level().gates[i].tick - game.ticks()) * trackSpeed / ticksPerSecond);
        if (z >= nearZ && z <= farZ) slices[count++] = {z, static_cast<int>(i), false};
    }
    std::sort(slices.begin(), slices.begin() + count, [](const Slice& a, const Slice& b) { return a.z > b.z; });
    std::array<Vec3, wallSides + 1> far{};
    std::array<float, wallSides + 1> farShades{};
    Section previous = sectionAt(view.mesh, view.distance + farZ, view.period);
    float previousZ = farZ;
    for (unsigned row = 0; row < count; ++row) {
        const auto slice = slices[row];
        const auto section = sectionAt(view.mesh, view.distance + slice.z, view.period);
        std::array<Vec3, wallSides + 1> current{};
        std::array<float, wallSides + 1> shades{};
        for (int i = 0; i <= wallSides; ++i)
            current[i] = view.cameraPoint(section.vertex(i * surfaceSides / wallSides), view.focal / slice.z);
        if (mode==DrawMode::Smooth) {
            const auto before=sectionAt(view.mesh,view.distance+slice.z-.05f,view.period);
            const auto after=sectionAt(view.mesh,view.distance+slice.z+.05f,view.period);
            for (int i=0;i<=wallSides;++i) {
                const int col=(i*surfaceSides/wallSides)%view.mesh.around;
                const auto around=view.cameraPoint(section.vertex((col+1)%view.mesh.around),view.focal/slice.z)-
                    view.cameraPoint(section.vertex((col+view.mesh.around-1)%view.mesh.around),view.focal/slice.z);
                const auto along=view.cameraPoint(after.vertex(col),view.focal/(slice.z+.05f))-
                    view.cameraPoint(before.vertex(col),view.focal/(slice.z-.05f));
                const auto normal=cross(along,around);
                const double length=std::sqrt(dot(normal,normal));
                const double diffuse=length>1e-8 ? std::max(0.0,dot(normal,Vec3{-.45,-.65,-.61})/length) : 0;
                shades[i]=static_cast<float>(.65+1.7*diffuse);
            }
        }
        if (row && previousZ - slice.z > .0001f) {
            for (int i = 0; i < wallSides; ++i) {
                Color color = colors[(i / 2) % 2];
                if (mode == DrawMode::Lit)
                    color = litColor(color, section.vertex(i * 2), section.vertex((i + 1) * 2),
                                     previous.vertex(i * 2), previousZ - slice.z);
                // Hidden-line wireframe keeps corners opaque, too.
                if (mode==DrawMode::Smooth)
                    view.smoothQuad(canvas,{current[i],current[i+1],far[i+1],far[i]},
                                    {shades[i],shades[i+1],farShades[i+1],farShades[i]},color);
                else view.quad(canvas,current[i], current[i+1], far[i+1], far[i], mode == DrawMode::Wireframe ? Void : color);
                if (mode == DrawMode::Wireframe || i % 3 == 0)
                    view.line(canvas,current[i], far[i], .65f, colors[i % 6 == 0 ? 3 : 2]);
            }
        }
        if (slice.rib) {
            for (int i = 0; i < wallSides; ++i)
                view.line(canvas,current[i], current[i+1], .65f, colors[2]);
        }
        if (slice.gate >= 0) {
            const bool active = static_cast<unsigned>(slice.gate) == game.passed();
            ring(canvas, view, rings[slice.gate], slice.z, active, active && game.state() == State::Failed && !game.timedOut());
        }
        far = current;
        farShades=shades;
        previous = section;
        previousZ = slice.z;
    }
}

Point scaledFromCenter(const Section& section, Point wall, float fraction) {
    return {section.center.x + (wall.x - section.center.x) * fraction,
            section.center.y + (wall.y - section.center.y) * fraction};
}

void ring(Canvas& canvas, const View& view, const RingShape& shape, float z, bool active, bool impact) {
    const float scale = view.focal / z;
    const auto section = sectionAt(view.mesh, view.distance + z, view.period);
    const auto point = [&](float column, float fraction) {
        return view.project(scaledFromCenter(section, section.angle(column), fraction), scale);
    };
    Point prevInner = point(shape.hazard.front(), .78f);
    Point prevOuter = point(shape.hazard.front(), 1.025f);
    for (int i = 1; i <= ringSegments; ++i) {
        const auto wall = section.angle(shape.hazard[i]);
        const Point nextInner = view.project(scaledFromCenter(section, wall, .78f), scale);
        const Point nextOuter = view.project(scaledFromCenter(section, wall, 1.025f), scale);
        canvas.quad(prevInner, prevOuter, nextOuter, nextInner, impact ? Red :
                    active && i % 4 < 3 ? Amber : AmberDark);
        if (active) canvas.line(prevInner, nextInner, 1, AmberLight);
        prevInner = nextInner;
        prevOuter = nextOuter;
    }

    if (!active) return;
    Point last = point(shape.gap.front(), 1);
    for (int i = 1; i <= gapSegments; ++i) {
        const Point next = point(shape.gap[i], 1);
        canvas.line(last, next, 1.4f, Cyan);
        last = next;
    }
    for (const float edge : {shape.gap.front(), shape.gap.back()})
        canvas.line(point(edge, .78f), point(edge, 1.025f), 1.7f, Cyan);
}

void ship(Canvas& canvas, const View& view, const Section& section, double angle, bool impact) {
    const Point wall = section.angle(angleColumn(angle));
    const Point center = view.project(scaledFromCenter(section, wall, .9f), view.focal / cameraLead);
    // Surface coordinates can twist along the track: orient the ship using
    // its actual radial position, just like the gate and wall geometry.
    const auto projectedWall = view.project(wall,view.focal/cameraLead);
    const auto projectedCenter = view.project(section.center,view.focal/cameraLead);
    const float dx = projectedWall.x - projectedCenter.x, dy = projectedWall.y - projectedCenter.y;
    const float length = std::sqrt(dx * dx + dy * dy);
    const float x = length > 1e-6f ? dx / length : 0;
    const float y = length > 1e-6f ? dy / length : 1;
    const auto offset = [=](float tangent, float outward) {
        return Point{center.x + tangent * y + outward * x, center.y - tangent * x + outward * y};
    };
    canvas.triangle(offset(-3,4), offset(3,4), offset(0,12), impact ? AmberDark : Purple);
    canvas.quad(offset(0,-10), offset(-9,6), offset(0,3), offset(9,6), impact ? Red : Cyan);
    canvas.triangle(offset(0,-7), offset(-3,1), offset(3,1), White);
}

void panel(Canvas& canvas, int y, int h, Color accent) {
    canvas.rect(47, y, 226, h, Edge);
    canvas.rect(48, y + 1, 224, h - 2, Panel);
    canvas.rect(47, y, 226, 2, accent);
}

void trackPreview(Canvas& canvas,const Game& game,double seconds) {
    constexpr int samples=192;
    std::array<Vec3,samples+1> points{};
    const unsigned level=game.levelIndex();
    const double length=trackClosed(level) ? trackLength(level) : std::min(trackLength(level),160.0);
    Vec3 center{};
    for (int i=0;i<=samples;++i) {
        const double distance=length*i/samples;
        points[i]=trackCenter(level,distance,game.level().surfacePeriod);
        center=center+points[i]*(1.0/(samples+1));
    }
    double radius=1;
    for (auto p:points) radius=std::max(radius,std::sqrt(dot(p-center,p-center)));
    const double angle=seconds*.65, ca=std::cos(angle),sa=std::sin(angle);
    const auto project=[&](Vec3 p) {
        p=p-center;
        const double x=ca*p.x+sa*p.z, z=-sa*p.x+ca*p.z;
        return Point{static_cast<float>(160+10*x/radius),
                     static_cast<float>(100+10*(.82*p.y+.57*z)/radius)};
    };
    for (int i=1;i<=samples;++i)
        canvas.line(project(points[i-1]),project(points[i]),1.2f,
                    i<samples/2 ? CyanDim : Cyan);
    const auto start=project(points[0]);
    canvas.rect(static_cast<int>(start.x)-1,static_cast<int>(start.y)-1,2,2,White);
}

// Two shallow convex hemispheres form a solid, rounded medal disc.
void medalFigure(Canvas& canvas,unsigned tier,float cx,float cy,float size,double seconds,DrawMode mode) {
    if (!tier) return;
    struct Face { Point a,b,c; float depth,sa,sb,sc; bool front; };
    std::array<Face,384> faces{};
    unsigned count=0;
    struct V { Vec3 point,normal; };
    const double yaw=seconds*.7, c=std::cos(yaw),d=std::sin(yaw);
    const auto rotate=[&](Vec3 v) {
        const double x=c*v.x+d*v.z,z=-d*v.x+c*v.z;
        return Vec3{x,.97*v.y-.243*z,.243*v.y+.97*z};
    };
    const auto vertex=[&](int i,int j) {
        const double u=i*6.28318530718/24,v=-1.57079632679+j*3.14159265359/8;
        const double x=std::cos(v)*std::cos(u),y=std::cos(v)*std::sin(u),z=std::sin(v);
        return V{rotate({x,y,.18*z}),unit(rotate({x,y,z/.18}))};
    };
    const auto light=[](Vec3 normal) {
        return static_cast<float>(.4+1.15*std::max(0.0,dot(normal,unit(Vec3{-.3,-.5,.8}))));
    };
    const auto add=[&](V a,V b,V c) {
        const auto normal=cross(b.point-a.point,c.point-a.point);
        if (dot(normal,normal)<1e-14) return;
        const auto project=[&](Vec3 v) { const float k=static_cast<float>(size*3/(3-v.z)); return Point{cx+static_cast<float>(v.x)*k,cy+static_cast<float>(v.y)*k}; };
        const auto n=unit(normal);
        const float flat=light(n);
        faces[count++]={project(a.point),project(b.point),project(c.point),static_cast<float>((a.point.z+b.point.z+c.point.z)/3),
                        mode==DrawMode::Smooth ? light(a.normal) : flat,
                        mode==DrawMode::Smooth ? light(b.normal) : flat,
                        mode==DrawMode::Smooth ? light(c.normal) : flat,n.z>0};
    };
    for (int i=0;i<24;++i) for (int j=0;j<8;++j) {
        const auto a=vertex(i,j),b=vertex(i+1,j),c=vertex(i+1,j+1),d=vertex(i,j+1);
        add(a,b,c); add(a,c,d);
    }
    std::sort(faces.begin(),faces.begin()+count,[](const Face& a,const Face& b){return a.depth<b.depth;});
    const Color color=tier==1 ? Amber : tier==2 ? Muted : AmberLight;
    for (unsigned i=0;i<count;++i) {
        const auto& f=faces[i];
        if (!f.front) continue;
        if (mode==DrawMode::Wireframe) {
            canvas.triangle(f.a,f.b,f.c,Panel);
            canvas.line(f.a,f.b,.5f,color); canvas.line(f.b,f.c,.5f,color); canvas.line(f.c,f.a,.5f,color);
        } else if (mode==DrawMode::Flat) canvas.triangle(f.a,f.b,f.c,color);
        else canvas.smoothTriangle(f.a,f.b,f.c,color,f.sa,f.sb,f.sc);
    }
}
const char* medalName(unsigned tier) { return tier==3 ? "GOLD" : tier==2 ? "SILVER" : tier==1 ? "BRONZE" : "NO MEDAL"; }

void overlay(Canvas& canvas, const Game& game, Controls controls,double seconds,bool mouseEnabled,const Config* config,int tutorialPage,DrawMode mode) {
    if (game.help()) {
        panel(canvas, 27, 150, Cyan);
        canvas.centered(33, "FLIGHT MANUAL", White, 2);
        canvas.centered(54, config && config->followCamera ? "F4 CAMERA: SHIP FOLLOW" : "F4 CAMERA: FIXED", Cyan);
        canvas.centered(66, "STEER THROUGH THE CYAN GAPS", Cyan);
        canvas.centered(80, "LEFT RIGHT / A D   STEER", Muted);
        canvas.centered(92, "MOUSE LEFT RIGHT   STEER", Muted);
        canvas.centered(104, mouseEnabled ? "F3 MOUSE ON / F2 SOUND" : "F3 MOUSE OFF / F2 SOUND", Cyan);
        canvas.centered(116, "ENTER / SPACE   START / RESUME", Muted);
        canvas.centered(128, "ESC PAUSE / F1 HELP", Muted);
        const char* extra = controls == Controls::Web ? "LEFT / RIGHT BUTTONS    STEER" :
                            controls == Controls::Dos ? "Q QUIT" : "F11 FULLSCREEN / Q QUIT";
        canvas.centered(140, "TAB SMOOTH / LIT / FLAT / WIRE", Cyan);
        canvas.centered(152, "UP DOWN / WHEEL  SPEED", Cyan);
        canvas.centered(164, extra, Muted);
        return;
    }
    if (tutorialPage>0) {
        panel(canvas,38,137,Cyan);
        canvas.centered(48,"FLIGHT SCHOOL",White,2);
        const char* titles[]={"","1 / 3  FIND THE OPENING","2 / 3  CONTROL YOUR PACE","3 / 3  CHASE YOUR RECORD"};
        canvas.centered(73,titles[std::clamp(tutorialPage,1,3)],Cyan);
        if (tutorialPage==1) {
            canvas.centered(94,"LEFT RIGHT / A D OR MOUSE",White);
            canvas.centered(109,"ROTATE INTO THE CYAN GAP",Muted);
            canvas.centered(124,"HITTING A RING ENDS THE RUN",Muted);
        } else if (tutorialPage==2) {
            canvas.centered(94,"UP DOWN / WHEEL CHANGE SPEED",White);
            canvas.centered(109,"GREEN PACE = TIME IN RESERVE",Green);
            canvas.centered(124,"RED PACE = SPEED UP WHEN SAFE",Red);
        } else {
            canvas.centered(94,"100 POINTS X CROSSING SPEED",White);
            canvas.centered(109,"1.50X = 150 POINTS PER RING",Cyan);
            canvas.centered(124,"RETRIES KEEP THIS SESSION'S GAPS",Muted);
        }
        canvas.centered(153,tutorialPage==3 ? "ENTER TO LAUNCH" : "ENTER FOR NEXT LESSON",White);
        return;
    }
    switch (game.state()) {
    case State::Ready: {
        panel(canvas, 43, 135, Cyan);
        canvas.centered(49, trackChapter(game.levelIndex()), Cyan);
        canvas.centered(66, "PHASE RUNNER", White, 2);
        if (!canvas.nativePreview()) trackPreview(canvas,game,seconds);
        canvas.centered(112, game.level().name, Muted);
        char briefing[40];
        std::snprintf(briefing, sizeof(briefing), "LIMIT %.1fS  AVG %.2fX", game.timeLimitSeconds(), game.requiredAverageSpeed());
        canvas.centered(128, briefing, Cyan);
        canvas.centered(141, config && game.levelIndex()==0 && !config->tutorialComplete ? "ENTER FOR FLIGHT SCHOOL" : "ENTER TO LAUNCH", White);
        canvas.centered(153, mouseEnabled ? "ARROWS MAP / F3 MOUSE ON" : "ARROWS MAP / F3 MOUSE OFF", Muted);
        if (config) {
            const auto& record=config->records[game.levelIndex()];
            char best[48];
            if (record.medal) std::snprintf(best,sizeof(best),"%s  BEST %d  %.2fS",medalName(record.medal),record.score,record.timeMs/1000.0);
            else std::snprintf(best,sizeof(best),"NO RECORD YET");
            canvas.centered(165,best,record.medal ? AmberLight : Muted);
        }
        break;
    }
    case State::Paused:
        panel(canvas, 69, 63, Cyan);
        canvas.centered(82, "PAUSED", White, 2);
        canvas.centered(108, "ENTER / ESC TO RESUME", Cyan);
        break;
    case State::Failed:
    case State::Complete: {
        const bool won = game.state() == State::Complete;
        const Color accent = won ? Green : Red;
        char summary[32];
        std::snprintf(summary, sizeof(summary), "%02u / %02u RINGS    %04d PTS",
                      game.passed(), game.level().gateCount, game.levelScore());
        panel(canvas,38,138,accent);
        canvas.centered(48,game.campaignComplete() ? "CAMPAIGN CLEAR" : won ? "COURSE CLEAR" : game.timedOut() ? "TIME EXPIRED" : "RING IMPACT",accent,2);
        canvas.centered(73,summary,White);
        char detail[64];
        if (won) {
            const auto medal=Config::medalFor(game);
            medalFigure(canvas,medal,75,112,20,seconds,mode);
            std::snprintf(detail,sizeof(detail),"%s  %.2F SEC",medalName(medal),game.elapsedSeconds());
            canvas.text(102,91,detail,AmberLight);
            if (config) {
                const auto& best=config->records[game.levelIndex()];
                std::snprintf(detail,sizeof(detail),"BEST %d PTS",best.score);
                canvas.text(102,107,detail,Cyan);
                std::snprintf(detail,sizeof(detail),"FASTEST %.2FS",best.timeMs/1000.0);
                canvas.text(102,121,detail,Muted);
            }
            if (!game.campaignComplete()) {
                const auto* name = levels[game.levelIndex()+1].name;
                constexpr float labelScale = .65f;
                const float nameScale = std::min(.65f, 60.0f / std::max(1, Canvas::textWidth(name)));
                canvas.text(238-Canvas::textWidth("NEXT COURSE",labelScale)/2,82,"NEXT COURSE",Cyan,labelScale);
                canvas.text(238-Canvas::textWidth(name,nameScale)/2,91,name,White,nameScale);
            }
        } else {
            if (game.timedOut()) std::snprintf(detail,sizeof(detail),"FINISHED %d%% OF THE DISTANCE",static_cast<int>(100*game.progress()));
            else std::snprintf(detail,sizeof(detail),"RING %u  MISSED BY %.1F DEG",game.passed()+1,game.impactMiss());
            canvas.centered(94,detail,White);
            std::snprintf(detail,sizeof(detail),"SPEED %.2FX  NEXT RING %d PTS",game.speed(),static_cast<int>(100*game.speed()));
            canvas.centered(109,detail,Cyan);
            canvas.centered(125,game.timedOut() ? "BUILD A GREEN PACE RESERVE" : "SLOW DOWN BEFORE HARD TURNS",Muted);
            canvas.centered(138,"RETRY KEEPS THE SAME OPENINGS",Muted);
        }
        canvas.centered(159,game.campaignComplete() ? "ENTER TO REPLAY" : won ? "ENTER FOR NEXT COURSE" : "ENTER TO RETRY",Cyan);
        break;
    }
    case State::Running:
        break;
    }
}

}

RingShapes buildRingShapes(const Level& level) {
    RingShapes shapes{};
    for (std::size_t i = 0; i < level.gateCount; ++i) {
        const auto& gate = level.gates[i];
        const double gapStart = gate.angle - gate.halfGap;
        const double gapEnd = gate.angle + gate.halfGap;
        const double span = 360 - 2 * gate.halfGap;
        for (int n = 0; n <= ringSegments; ++n)
            shapes[i].hazard[n] = angleColumn(gapEnd + span * n / ringSegments);
        for (int n = 0; n <= gapSegments; ++n)
            shapes[i].gap[n] = angleColumn(gapStart + 2 * gate.halfGap * n / gapSegments);
    }
    return shapes;
}

void drawScene(Canvas& canvas, const Game& game, const Mesh& mesh, const RingShapes& rings, Controls controls, DrawMode mode, double animationSeconds,bool mouseEnabled,const Config* config,int tutorialPage) {
    canvas.rect(0, 0, width, height, Void);
    const auto& level = game.level();
    const float distance = static_cast<float>(game.ticks() * trackSpeed / ticksPerSecond);
    const auto shipSection = sectionAt(mesh, distance + cameraLead, level.surfacePeriod);
    const auto cameraSection = sectionAt(mesh, distance, level.surfacePeriod);
    // Aim at the ship in world space from the camera's own track frame.
    auto eye = trackFrame(game.levelIndex(),distance,level.surfacePeriod);
    eye.center = eye.point(cameraSection.center.x,cameraSection.center.y);
    const auto target = trackFrame(game.levelIndex(),distance+cameraLead,level.surfacePeriod)
                            .point(shipSection.center.x,shipSection.center.y);
    eye.forward = unit(target-eye.center);
    eye.right = unit(cross(eye.down,eye.forward));
    eye.down = cross(eye.forward,eye.right);
    if (config && config->followCamera) {
        // Roll using the actual projected rail, including twisted/noncircular
        // sections. Steering still uses the original world-space ship angle.
        const auto frame=trackFrame(game.levelIndex(),distance+cameraLead,level.surfacePeriod);
        const auto wall=shipSection.angle(angleColumn(game.angle()));
        const auto point=scaledFromCenter(shipSection,wall,.9f);
        auto delta=frame.point(point.x,point.y)-eye.center;
        const double x=dot(delta,eye.right),y=dot(delta,eye.down);
        const double radius=std::sqrt(x*x+y*y);
        if (radius>1e-9) {
            const auto right=eye.right,down=eye.down;
            eye.right=right*(y/radius)-down*(x/radius);
            eye.down=right*(x/radius)+down*(y/radius);
            // Follow the rail radially so the ship stays at (160,156), even
            // when a section widens or bends. The forward axis stays smooth.
            const double focal=game.levelIndex()==0 ? 336.0 : 292.0;
            eye.center=eye.center+eye.down*(dot(delta,eye.down)-(156-centerY)*dot(delta,eye.forward)/focal);
        }
    }
    const View view{mesh, distance, level.surfacePeriod, game.levelIndex() == 0 ? 336.0f : 292.0f,
                    game.levelIndex(), eye};
    tunnel(canvas, view, game, rings, mode);
    ship(canvas, view, shipSection, game.angle(), game.state() == State::Failed && !game.timedOut());

    char status[32];
    canvas.rect(0, 0, width, 26, Panel);
    canvas.rect(0, 26, width, 1, Edge);
    std::snprintf(status, sizeof(status), "RINGS %02u/%02u", game.passed(), level.gateCount);
    canvas.text(8, 6, status, White);
    std::snprintf(status, sizeof(status), "%02d SEC", static_cast<int>(std::ceil(game.remainingSeconds())));
    canvas.centered(6, status, Cyan);
    std::snprintf(status, sizeof(status), "MAP %u/%u  %s", game.levelIndex() + 1, levelCount, level.name);
    canvas.centered(16, status, Muted, .8f);
    std::snprintf(status, sizeof(status), "SCORE %05d", game.score());
    canvas.text(width - 8 - Canvas::textWidth(status), 6, status, White);
    canvas.rect(0, height - 20, width, 20, Panel);
    canvas.rect(0, height - 20, width, 1, Edge);
    std::snprintf(status, sizeof(status), "%.2fX", game.speed());
    canvas.text(8, height - 17, status, Cyan);
    canvas.text(50,height-17,mouseEnabled ? "M" : "-",mouseEnabled ? Cyan : Muted);
    canvas.rect(8, height - 7, 56, 4, Edge);
    canvas.rect(8, height - 7, static_cast<int>(56 * game.speed() / 4), 4, Cyan);
    std::snprintf(status, sizeof(status), "DIST %3d%%", static_cast<int>(100 * game.progress()));
    canvas.text(135, height - 17, status, Muted);
    canvas.rect(75, height - 7, 170, 4, Edge);
    canvas.rect(75, height - 7, static_cast<int>(170 * game.progress()), 4, Cyan);
    const double rawBalance=100*game.scheduleBalance();
    const double magnitude=std::floor(std::abs(rawBalance)*10+.5)/10;
    const double balance=magnitude==0 ? 0 : rawBalance<0 ? -magnitude : magnitude;
    const Color balanceColor=balance>0 ? Green : balance<0 ? Red : Muted;
    std::snprintf(status, sizeof(status), "%+.1f%%", balance);
    const int labelWidth=Canvas::textWidth(status);
    canvas.text(284-labelWidth/2, height - 17, status, balanceColor);
    // Zero is centered. Each half reaches full scale at a 25% budget margin.
    canvas.rect(256,height-7,56,4,Edge);
    if (balance!=0) {
        const int length=std::clamp(static_cast<int>(std::floor(28*magnitude/25+.5)),1,28);
        canvas.rect(balance>0 ? 284 : 284-length,height-7,length,4,balanceColor);
    }
    overlay(canvas, game, controls, animationSeconds,mouseEnabled,config,tutorialPage,mode);
}

}


