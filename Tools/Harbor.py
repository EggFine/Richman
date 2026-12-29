"""Build the original Richman 9.0 miniatures in a fresh Blender process.

blender --background --factory-startup --python Tools/Harbor.py
The library is exported with independent, named, Y-up pivots. The .blend
under out/ is an editable assembly sheet, not part of the runtime package.
"""
from pathlib import Path
from functools import lru_cache
from collections import defaultdict
from math import cos, sin, pi, sqrt, atan2
import json
import struct
import bpy
import bmesh
from mathutils import Vector, Matrix

ROOT = Path(__file__).resolve().parents[1]
SCENE = bpy.data.scenes.new("Harbor / model library")
TAU = 2*pi
CREAM, INK, GOLD, MILK = 0xffecc3, 0x18233d, 0xffb127, 0xfffcf3
RUBBER, CHROME, GLASS, WOOD = 0x1a2340, 0xb7d7de, 0x247aab, 0x995337
PALETTE = [0x1875ec, 0xe33452, 0x06af80, 0x8d55df, 0xff802d, 0x05acc4, 0xff68a1, 0xa66748]
FUR = [0xffa139, 0x38384a, 0x74db48, 0xf5dcff, 0xff9725, 0xfffbef, 0xff9fba, 0xc47547]
parts, swatches = {}, {}
LOD = False
V = Vector

def vec(p):
    return p[0],-p[2],p[1]

def linear(c):
    return tuple(((c>>k & 255)/255)**2 for k in (16,8,0))

def rot(angle,axis='Z'):
    return Matrix.Rotation(angle,3,axis)

def mat(color,rough=.62,glow=0):
    return color,rough,glow

def unpack(color):
    return mat(color) if isinstance(color,int) else color

@lru_cache(None)
def softened(x,y,z,b):
    m=bmesh.new()
    bmesh.ops.create_cube(m,size=2)
    for v in m.verts:
        v.co=V((v.co.x*x,v.co.y*y,v.co.z*z))
    if b:
        bmesh.ops.bevel(m,geom=list(m.edges),offset=min(.92*min(x,y,z),b),
                         segments=2 if b>=.04 else 1,affect='EDGES',profile=.5)
    bmesh.ops.triangulate(m,faces=list(m.faces))
    m.normal_update()
    m.verts.index_update()
    verts=[tuple(v.co) for v in m.verts]
    faces=[(tuple(v.index for v in f.verts),tuple(f.normal)) for f in m.faces]
    m.free()
    return verts,faces

class Part:
    def __init__(self,name):
        if LOD:name="distant_"+name
        assert name not in parts
        parts[name]=self
        self.name=name
        self.groups=defaultdict(lambda:[[],[],[],[],{}])

    def tri(self,a,b,c,color):
        tint,r,e=unpack(color)
        pos,norm,colors,indices,known=self.groups[(r,e)]
        cross=(b[0]-a[0]).cross(c[0]-a[0])
        if cross.length_squared<1e-16:return
        if cross.dot(a[1]+b[1]+c[1])<0:b,c=c,b
        for p,n in (a,b,c):
            key=tuple(p)+tuple(n)+(tint,)
            if key not in known:
                known[key]=len(pos)
                pos.append(tuple(p))
                norm.append(tuple(n))
                colors.append(tint)
            indices.append(known[key])

    def box(self,p,h,c,b=.0,R=None):
        if LOD and max(h)<.245 and min(h)<.019 and self.name!="distant_zebra":return
        verts,faces=softened(*h,0 if LOD else b)
        if R is None:R=Matrix.Identity(3)
        pts=[V(p)+R@V(v) for v in verts]
        for f,normal in faces:
            n=R@V(normal)
            self.tri(*[(pts[id],n) for id in f],c)

    def band(self,rows,c,closed=True):
        for a,b in zip(rows,rows[1:]):
            for i in range(len(a) if closed else len(a)-1):
                j=(i+1)%len(a)
                self.tri(a[i],a[j],b[i],c)
                self.tri(a[j],b[j],b[i],c)

    def ball(self,p,h,c,s=12,R=None):
        if R is None:R=Matrix.Identity(3)
        if isinstance(h,(float,int)):h=(h,h,h)
        if LOD:
            if max(h)<.031 and "eyes" not in self.name:return
            s=max(6,min(14,2*round(s*.32)))
        rows=[]
        for j in range(s//2+1):
            v=pi*(j/(s//2)-.5)
            row=[]
            for i in range(s):
                u=TAU*i/s
                a=(cos(v)*cos(u),sin(v),cos(v)*sin(u))
                q=V([a[k]*h[k] for k in range(3)])
                n=V([a[k]/h[k] for k in range(3)]).normalized()
                row.append((V(p)+R@q,R@n))
            rows.append(row)
        self.band(rows,c)

    def rod(self,a,b,r,c,s=9,end=None):
        if LOD:
            if r<.016 and not self.name.endswith("ripple"):return
            s=max(5,s//2)
        a,b=V(a),V(b)
        d=(b-a).normalized()
        if end is None:end=r
        u=d.orthogonal().normalized()
        v=d.cross(u)
        axis=(r-end)/max((b-a).length,1e-7)
        rows=[]
        for p,radius,cap in [(a,r,-1),(b,end,1)]:
            ring=[]
            for i in range(s):
                f=TAU*i/s
                n=u*cos(f)+v*sin(f)
                ring.append((p+radius*n,(n+axis*d).normalized()))
            rows.append(ring)
            for i in range(s):self.tri((p,d*cap),(ring[i][0],d*cap),(ring[i-1][0],d*cap),c)
        self.band(rows,c)

    def torus(self,p,r,t,c,s=20,R=None):
        if R is None:R=Matrix.Identity(3)
        rows=[]
        if LOD:s=max(8,s//2)
        rings=5 if LOD else 8
        for j in range(rings+1):
            v=TAU*j/rings
            row=[]
            for i in range(s):
                a=TAU*i/s
                n=V((cos(a),sin(a),0))
                d=n*cos(v)+V((0,0,sin(v)))
                row.append((V(p)+R@(r*n+t*d),R@d))
            rows.append(row)
        self.band(rows,c)

    def hull(self,sections,c,power=.58):
        # Sections along the vehicle axis. A superellipse keeps a rounded shoulder.
        rings=[]
        for x,y,h,w in sections:
            row=[]
            for k in range(20):
                u=k*TAU/20
                def squircle(f):return (1 if f>=0 else -1)*abs(f)**power
                row.append(V((x,y+h*squircle(cos(u)),w*squircle(sin(u)))))
            rings.append(row)
        rows=[]
        for j,row in enumerate(rings):
            section=[]
            for i,q in enumerate(row):
                tangent=row[(i+1)%20]-row[i-1]
                axis=rings[min(j+1,len(rings)-1)][i]-rings[max(0,j-1)][i]
                section.append((q,tangent.cross(axis).normalized()))
            rows.append(section)
        self.band(rows,c)
        for row,sign in [(rings[0],-1),(rings[-1],1)]:
            n=V((sign,0,0))
            for i in range(2,len(row)):self.tri((row[0],n),(row[i-1],n),(row[i],n),c)

    def object(self,offset):
        # Make a real editable Blender mesh with vertex colour, split normals and finishes.
        me=bpy.data.meshes.new(self.name)
        verts,faces,ns,colors,material_ids=[],[],[],[],[]
        for key,(pts,norm,tints,ids,_) in self.groups.items():
            rough,emit=key
            if key not in swatches:
                m=bpy.data.materials.new(f"Finish {rough} / {emit}")
                if not m.node_tree:m.use_nodes=True
                node=m.node_tree.nodes.get("Principled BSDF")
                node.inputs["Roughness"].default_value=rough
                vc=m.node_tree.nodes.new("ShaderNodeVertexColor")
                vc.layer_name="Pigment"
                m.node_tree.links.new(vc.outputs["Color"],node.inputs["Base Color"])
                if emit:
                    m.node_tree.links.new(vc.outputs["Color"],node.inputs["Emission Color"])
                    node.inputs["Emission Strength"].default_value=emit
                swatches[key]=m
            material_ids.extend([len(me.materials)]*(len(ids)//3))
            me.materials.append(swatches[key])
            base=len(verts)
            verts.extend(vec(v) for v in pts)
            ns.extend(vec(v) for v in norm)
            colors.extend(linear(c)+(1.,) for c in tints)
            faces.extend(tuple(base+q for q in ids[j:j+3]) for j in range(0,len(ids),3))
        me.from_pydata(verts,[],faces)
        me.update()
        me.shade_smooth()
        me.polygons.foreach_set("material_index",material_ids)
        me.normals_split_custom_set_from_vertices(ns)
        attr=me.color_attributes.new(name="Pigment",type='FLOAT_COLOR',domain='POINT')
        attr.data.foreach_set('color',[a for color in colors for a in color])
        ob=bpy.data.objects.new(self.name,me)
        ob.location=offset
        SCENE.collection.objects.link(ob)
        return ob

def export():
    # Indexed GLB. Preserve linear colours and palette finishes without baking
    # the assembly-sheet placement into individual animated components.
    doc=dict(asset={"version":"2.0","generator":"Richman / Blender Harbor.py"},scene=0,
             scenes=[{"nodes":list(range(len(parts)))}],nodes=[],meshes=[],bufferViews=[],accessors=[],materials=[])
    data=bytearray()
    def accessor(values,code,kind,ctype,position=False):
        while len(data)%4:data.append(0)
        start=len(data)
        pack=struct.Struct('<'+code).pack
        for value in values:data.extend(pack(*value))
        item={"bufferView":len(doc['bufferViews']),"type":kind,"count":len(values),"componentType":ctype}
        doc['bufferViews'].append(dict(buffer=0,byteOffset=start,byteLength=len(data)-start))
        if position:
            item['min']=list(map(min,zip(*values)))
            item['max']=list(map(max,zip(*values)))
        doc['accessors'].append(item)
        return len(doc['accessors'])-1
    for i,(name,part) in enumerate(parts.items()):
        if not part.groups:raise ValueError("Empty part: "+name)
        ob=part.object((i%9*3.6,i//9*3.4,0))
        primitives=[]
        emitted=0
        for (rough,glow),(pts,ns,colors,ids,_) in part.groups.items():
            emitted+=len(ids)//3
            m=dict(pbrMetallicRoughness=dict(roughnessFactor=rough,metallicFactor=0),emissiveFactor=[glow]*3)
            if m not in doc['materials']:doc['materials'].append(m)
            attrib=dict(POSITION=accessor(pts,"3f","VEC3",5126,True),
                        NORMAL=accessor(ns,"3f","VEC3",5126),
                        COLOR_0=accessor([linear(c) for c in colors],"3f","VEC3",5126))
            ind=accessor([(v,) for v in ids],"I","SCALAR",5125)
            primitives.append(dict(attributes=attrib,indices=ind,material=doc['materials'].index(m)))
        assert len(ob.data.polygons)==emitted
        doc['nodes'].append(dict(name=name,mesh=i))
        doc['meshes'].append(dict(name=name,primitives=primitives))
    while len(data)%4:data.append(0)
    doc['buffers']=[dict(byteLength=len(data))]
    text=json.dumps(doc,separators=(',',':')).encode()
    text+=b' '*(-len(text)%4)
    out=ROOT/"Assets"/"Harbor.glb"
    out.write_bytes(struct.pack('<4sIIII',b'glTF',2,28+len(text)+len(data),len(text),0x4e4f534a)+text+
                    struct.pack('<II',len(data),0x004e4942)+data)
    bpy.context.window.scene=SCENE
    (ROOT/"out").mkdir(exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/"out"/"Harbor.blend"),compress=True)
    print("Exported",len(parts),"parts,",sum(len(o.data.polygons) for o in SCENE.objects),"triangles,",len(data),"bytes")


def wheelset():
    w=Part("wheel")
    w.torus((0,0,0),.189,.076,mat(RUBBER,.94),22)
    w.rod((0,0,-.058),(0,0,.058),.165,mat(0x32425d,.45),18)
    w.torus((0,0,.069),.146,.018,mat(MILK,.36),16)
    for i in range(5):
        a=TAU*i/5
        w.box((.084*cos(a),.084*sin(a),.071),(.061,.022,.014),mat(CHROME,.19),R=rot(a))
    w.rod((0,0,.063),(0,0,.105),.056,mat(GOLD,.28),12)
    gear=Part("brake")
    for sign in (-1,1):
        gear.ball((-.977,.359,sign*.372),(.029,.057,.072),mat(0xff1c1c,.35,1),10)

def car(id):
    c=Part(f"kart{id}")
    body=mat(PALETTE[id],.265)
    secondary=mat([0x094cae,0x9d1945,0x06775a,0x55209a,0xc03e20,0x15688e,0xb93276,0x633633][id],.36)
    trim=mat(CREAM,.34)
    alloy=mat(CHROME,.24)
    # An open cockpit, rounded rocker panels, bonnet and fenders.
    shoulder=[.227,.304,.238,.202,.245,.31,.197,.265][id]
    bonnet=[.204,.23,.176,.168,.223,.268,.173,.246][id]
    grille=[.318,.421,.304,.269,.376,.457,.296,.43][id]
    c.hull([(-.97,.32,.103,.36),(-.89,.337,.181,.501),(-.65,.353,shoulder,.534),
            (-.33,.318,.199,.491),(.16,.299,.186,.488),(.59,.325,bonnet,.531),
            (.879,.326,.159,.493),(1.005,.316,.112,grille)],body,power=[.58,.46,.82,.62,.38,.38,.81,.32][id])
    c.hull([(-.907,.156,.042,.381),(-.843,.133,.053,.498),(.84,.134,.054,.492),(.961,.155,.038,.334)],secondary)
    c.ball((-.158,.472,0),(.48,.083,.424),INK,16)
    c.box((-.55,.65,0),(.117,.243,.319),mat(0x763b2c,.72),.11,rot(.19))
    c.box((-.558,.738,0),(.115,.161,.30),mat(0xdd7742),.094,rot(.19))
    for side in (-1,1):
        for x in (-.613,.614):
            c.ball((x,.417,.441*side),(.337,.145,.163),body,14)
            for j in range(9):
                a=pi*j/9
                b=pi*(j+1)/9
                c.rod((x+.281*cos(a),.251+.281*sin(a),side*.588),
                      (x+.281*cos(b),.251+.281*sin(b),side*.588),.018,alloy,6)
        c.box((0,.229,.479*side),(.283,.036,.047),trim,.026)
        c.box((-.174,.395,.494*side),(.086,.015,.021),alloy,.013)
        c.ball((-.02,.318,.497*side),(.116,.103,.017),trim,10)
        c.box((.005,.322,.516*side),(.021,.072,.007),secondary,R=rot(.19))
        c.rod((.281,.431,.38*side),(.239,.623,.608*side),.021,INK)
        c.ball((.239,.632,.62*side),(.056,.081,.107),body,10)
        c.ball((.199,.632,.62*side),(.023,.056,.081),alloy,10)
        c.ball((.864,.42,.364*side),(.108,.099,.123),alloy,12)
        c.ball((.918,.441,.364*side),(.071,.079,.089),mat(0xffec9a,.15,.76),12)
        c.ball((-.921,.351,.371*side),(.058,.079,.091),mat(0xb30924,.26),10)
        c.rod((-.903,.192,.421*side),(-.996,.182,.398*side),.049,alloy)
        c.rod((.279,.478,.4*side),(.197,.723,.382*side),.022,alloy)
        if id in (0,3,4):c.box((.627,.315+bonnet,.106*side),(.277,.012,.047),trim,.01,rot(-.097))
    c.rod((.191,.713,-.39),(.191,.713,.39),.014,alloy)
    c.box((.25,.587,0),(.022,.099,.38),mat(0x89d8ed,.18),.012,rot(.294))
    c.ball((.991,.316,0),(.043,.089,.252),INK,12)
    for i in range(-3,4):c.rod((1.028,.257,i*.054),(1.028,.367,i*.054),.009,CHROME,6)
    c.box((1.001,.18,0),(.041,.04,.375),alloy,.034)
    c.rod((.193,.529,0),(.086,.645,0),.043,INK)
    c.torus((.094,.657,0),.181,.02,INK,16,rot(1.03,'Y')@rot(-.28,'X'))
    if id==0:
        c.box((-.804,.616,0),(.092,.037,.541),secondary,.032)
        for i in (-1,1):c.box((-.792,.532,.397*i),(.028,.092,.024),CHROME)
    elif id==1:
        # Long touring tail, chrome collar and spare wheel.
        c.box((-.787,.588,0),(.152,.101,.403),mat(0x82213a,.4),.068)
        c.torus((-.954,.478,0),.164,.054,RUBBER,16,rot(pi/2,'Y'))
        c.rod((.85,.485,0),(.85,.697,0),.02,GOLD)
        c.ball((.85,.706,0),.047,GOLD,8)
        for side in (-1,1):c.box((.698,.541,side*.154),(.128,.023,.044),INK,.016)
    elif id==2:
        # Frog buggy with a roll bar and raised lamp pods.
        c.torus((-.585,.59,0),.453,.037,trim,18,rot(pi/2,'Y'))
        for side in (-1,1):
            c.ball((.645,.56,.311*side),(.139,.124,.132),secondary,12)
            c.ball((.729,.59,.312*side),.09,mat(0xffef80,.25,.7),10)
    elif id==3:
        for sign in (-1,1):
            c.box((-.768,.654,.36*sign),(.087,.239,.038),body,.035,rot(.391))
            c.ball((.753,.237,.559*sign),(.334,.044,.08),trim,10)
        c.box((-.927,.814,0),(.137,.042,.669),trim,.04)
    elif id==4:
        for sign in (-1,1):
            for j in range(3):
                c.box((.407+j*.125,.568,.345*sign),(.038,.017,.131),INK,R=rot(.21*sign,"Y"))
            c.rod((-.806,.41,.39*sign),(-.885,.782,.39*sign),.057,alloy,8)
        c.box((.977,.269,0),(.036,.035,.466),INK)
    elif id==5:
        c.box((-.798,.608,0),(.195,.14,.414),mat(0x915335),.048)
        for sign in (-1,1):
            c.box((-.798,.61,.219*sign),(.201,.15,.044),GOLD,.035)
            c.rod((.95,.31,.269*sign),(1.061,.301,.269*sign),.089,GOLD,9)
        c.box((.997,.225,0),(.067,.074,.485),INK,.052)
    elif id==6:
        c.hull([(-.941,.483,.059,.368),(-.683,.618,.118,.443),(-.534,.61,.077,.495)],trim,.84)
        for sign in (-1,1):
            c.ball((.563,.499,sign*.174),(.126,.019,.094),MILK,10)
            c.ball((-.801,.571,.479*sign),(.086,.177,.026),body,10,rot(.37))
        c.ball((.556,.52,0),.054,GOLD,8)
    else:
        c.box((.727,.513,0),(.223,.084,.282),secondary,.054)
        c.box((1.023,.224,0),(.083,.06,.536),INK,.053)
        for k in (-1,1):
            c.rod((-.744,.49,.418*k),(-.863,.911,.441*k),.043,INK)
            c.ball((-.865,.914,.441*k),.082,mat(GOLD,.3,1),9)
            c.box((-.742,.533,.449*k),(.21,.066,.081),GOLD,.035)
        c.rod((-.863,.91,-.447),(-.863,.91,.447),.04,INK)
    # Seated body and paws remain attached to the wheel. Head and eyelids move independently.
    c.ball((-.223,.718,0),(.268,.291,.292),secondary,14)
    c.ball((-.163,.784,0),(.234,.227,.272),body,12)
    c.torus((-.205,.911,0),.217,.048,trim,14,rot(pi*.5,'X'))
    for side in (-1,1):
        c.rod((-.264,.823,.232*side),(.055,.733,.173*side),.088,body,10,.073)
        c.ball((.083,.728,.17*side),(.09,.087,.081),CREAM,10)
    c.ball((.026,.855,0),.059,mat(GOLD,.3),10)

def character(id):
    h=Part(f"head{id}")
    fur=FUR[id]
    eye=Part(f"eyes{id}")
    h.ball((0,0,0),(.437,.394,.495),fur,32)
    h.ball((.206,-.101,0),(.278,.206,.419),CREAM if id!=6 else 0xf77590,18)
    for side in (-1,1):
        if id==0:
            R=rot(side*.45,"X")
            h.ball((-.07,.261,side*.342),(.129,.251,.166),fur,14,R)
            h.ball((-.002,.29,side*.354),(.092,.155,.089),0xf37353,12,R)
            h.ball((.326,.146,side*.192),(.054,.041,.079),CREAM,10,rot(side*.18,'X'))
        elif id==2:
            h.ball((.134,.289,side*.23),(.182,.22,.199),fur,14)
            h.ball((.281,.288,side*.23),(.099,.143,.132),MILK,12)
        elif id==3:
            R=rot(.274*side,"X")
            h.ball((-.061,.455,.195*side),(.137,.447,.147),fur,16,R)
            h.ball((.031,.477,.20*side),(.067,.347,.093),0xff89a9,14,R)
        elif id==1:
            R=rot(.467*side,"X")
            h.ball((-.061,.279,side*.344),(.123,.222,.132),fur,12,R)
            h.ball((.012,.294,side*.345),(.083,.141,.079),0xf47c8d,10,R)
            for j in range(2):
                h.rod((.344,-.103-.025*j,.328*side),(.369,-.066-.092*j,.566*side),.008,INK,5)
        elif id==6:
            h.ball((-.029,.305,.294*side),(.076,.162,.117),fur,12,rot(-.414*side,"X"))
        else:
            ear=INK if id==5 else fur
            h.ball((-.091,.303,side*.313),(.139,.169,.143),ear,14)
            h.ball((-.006,.314,side*.31),(.087,.116,.093),0xd46a5e,10)
            if id==4:
                for j in range(3):
                    h.ball((.22,.055+j*.071,side*(.396-.023*j)),(.1,.019,.048),INK,10,rot(.37))
            if id==5:
                h.ball((.347,.036,.201*side),(.096,.137,.127),INK,14,rot(.311*side,'X'))
        h.ball((.351,-.055,side*.303),(.041,.035,.073),0xff7565,10)
        h.ball((.389,-.071,side*.064),(.121,.079,.109),MILK,12)
        ex,ez=(.377,.23*side) if id==2 else (.417 if id==5 else .401,.197*side)
        eye.ball((ex,0,ez),(.054,.083,.072),mat(0x231a2a,.32),18)
        eye.ball((ex+.048,.029,ez+.018),(.012,.022,.02),mat(MILK,.55,.37),9)
        eye.ball((ex+.046,-.026,ez-.019),.01,MILK,8)
    h.ball((.449,-.153,0),(.036,.056,.084),0x611931,16)
    h.ball((.476,-.176,0),(.019,.03,.054),0xfb6a73,12)
    if id!=2:h.ball((.486,-.028,0),(.064,.05,.091),mat(0xff6696 if id in (3,6) else INK,.37),12)
    if id in (0,4):
        h.ball((-.064,.346,0),(.359,.198,.356),mat(PALETTE[id],.46),18)
        h.ball((.258,.32,0),(.251,.035,.355),mat(PALETTE[id],.36),16)
        h.ball((-.069,.552,0),.044,GOLD,10)
        h.rod((.234,.43,0),(.277,.437,0),.082,mat(GOLD,.28),12)
        # Five-point badge on the cap.
        for j in range(5):
            a=j*TAU/5
            h.rod((.284,.437,0),(.285,.437+.068*cos(a),.068*sin(a)),.027,CREAM,6,.006)

    elif id==1:
        h.rod((0,.316,0),(0,.379,0),.352,PALETTE[1],20)
        h.rod((0,.374,0),(0,.625,0),.232,0x9d1836,20,.26)
        h.rod((0,.421,0),(0,.476,0),.251,GOLD,20)
        h.rod((0,.61,0),(0,.687,0),.27,PALETTE[1],20)
    elif id==2:
        for i in range(3):h.rod((-.023,.366,(i-1)*.093),(-.023,.557-.043*abs(i-1),(i-1)*.118),.051,GOLD,8,.021)
    elif id==3:
        for sign in (-1,1):h.ball((.117,.393,.132*sign),(.095,.089,.151),0xe73381,12)
        h.ball((.173,.405,0),.079,GOLD,10)
    elif id==5:
        for sign in (-1,1):
            h.torus((.454,.045,.21*sign),.125,.012,GOLD,18,rot(pi*.5,"Y"))
    elif id==6:
        h.ball((0,.359,0),(.302,.143,.331),PALETTE[id],14)
        h.rod((0,.438,0),(-.063,.627,.022),.027,WOOD)
        h.ball((-.06,.534,.107),(.075,.031,.173),0x20b65b,10,rot(-.43,"X"))
        h.ball((.475,-.046,0),(.071,.068,.117),0xfa799b,12)
    else:
        h.ball((-.14,.338,0),(.26,.105,.271),0x69382a,16)
        for sign in (-1,1):h.ball((-.089,.378,.268*sign),(.142,.118,.062),GOLD,10)
        h.box((.064,.363,0),(.136,.031,.34),PALETTE[7],.029)


def foundation():
    a=Part("courtyard")
    a.box((0,.021,0),(.806,.038,.674),0x5bbe82,.038)
    a.box((0,.062,-.063),(.719,.036,.531),0xffddaa,.034)
    for k in range(3):a.box((0,.074,.481+.084*k),(.167,.018,.037),0xffedce,.011)
    for i in (-1,1):
        a.box((.494*i,.115,.552),(.231,.054,.081),0xe07c47,.041)
        a.ball((.494*i,.191,.552),(.231,.094,.088),0x28ad66,10)
        for j in range(-1,2):a.ball((.501*i+.12*j,.265,.567),.045,0xffdf3d if j else 0xff4461,8)

def facade(kind,body,trim):
    glass=mat(0x35799c,.19,.74)
    entrance=Part(kind+"Entry")
    entrance.box((0,.285,-.054),(.66,.285,.455),body,.038)
    entrance.box((0,.041,-.05),(.696,.04,.479),trim,.027)
    for sign in (-1,1):
        entrance.box((.624*sign,.299,.416),(.057,.266,.044),MILK,.015)
        entrance.box((.373*sign,.307,.419),(.127,.143,.022),INK)
        entrance.box((.373*sign,.314,.44),(.105,.115,.011),glass)
        entrance.box((.373*sign,.313,.46),(.009,.132,.012),CREAM)
        entrance.box((.37*sign,.166,.444),(.143,.018,.036),MILK)
        for i in (-1,1):
            entrance.box((.661*sign,.314,.20*i-.05),(.012,.136,.126),glass)
            entrance.box((.68*sign,.186,.20*i-.05),(.026,.015,.151),trim)
    entrance.box((0,.227,.418),(.173,.225,.02),0x743b28)
    entrance.box((0,.237,.448),(.131,.197,.017),glass if kind!="house" else 0xc76036)
    entrance.box((0,.321,.471),(.087,.071,.012),glass)
    entrance.ball((.083,.182,.469),.026,GOLD,8)
    entrance.box((0,.031,.488),(.207,.029,.107),0xfff8c9,.017)
    floor=Part(kind+"Floor")
    floor.box((0,.182,-.039),(.629,.183,.437),body,.023)
    floor.box((0,.025,-.038),(.697,.032,.487),trim,.024)
    for i in (-1,0,1):
        for sign in (-1,1):
            floor.box((i*.38,.211,.445*sign-.039),(.121,.11,.021),glass)
            floor.box((i*.38,.211,.47*sign-.039),(.008,.106,.008),CREAM)
    for sign in (-1,1):
        for i in (-1,1):
            floor.box((sign*.627,.207,.197*i-.039),(.019,.116,.119),glass)
    roof=Part(kind+"Roof")
    roof.box((0,.02,-.038),(.719,.048,.548),MILK,.034)
    if kind=="house":
        for sign in (-1,1):
            slope=rot(-sign*.449)
            roof.box((sign*.346,.204,-.037),(.414,.065,.54),trim,.038,slope)
            for j in range(-4,5):
                roof.box((.344*sign,.27,j*.116-.031),(.407,.018,.016),0xd94728,.012,slope)
        roof.rod((0,.43,-.626),(0,.43,.543),.055,0xf79044)
        roof.box((0,.166,.24),(.279,.151,.253),CREAM,.024)
        roof.rod((0,.224,.493),(0,.224,.528),.103,glass,16)
        roof.box((-.368,.376,-.217),(.087,.185,.091),0xbc4a32,.022)
        roof.box((-.368,.556,-.217),(.113,.04,.113),CREAM)
        entrance.box((0,.479,.464),(.24,.035,.096),trim,.02)
        for sign in (-1,1):
            floor.box((sign*.375,.116,.47),(.172,.055,.069),MILK,.019)
            floor.ball((sign*.375,.175,.484),(.149,.069,.065),0x49ad64,8)
    elif kind=="hotel":
        entrance.box((0,.52,.516),(.446,.061,.226),trim,.042)
        for sign in (-1,1):entrance.rod((sign*.342,.038,.642),(sign*.342,.459,.642),.019,GOLD)
        floor.box((0,.073,.482),(.67,.026,.139),MILK,.023)
        floor.box((0,.161,.595),(.658,.072,.017),trim)
        for j in range(-3,4):floor.box((.185*j,.166,.61),(.016,.077,.012),GOLD)
        roof.box((0,.113,-.053),(.63,.092,.479),trim,.057)
        roof.box((0,.198,-.192),(.435,.077,.23),0x207993,.044)
        roof.box((0,.253,.365),(.371,.179,.071),0x123e64,.046)
        for k in (-1,1):
            roof.box((.074*k,.26,.446),(.023,.111,.016),mat(GOLD,.34,1))
            for j in (1,2):roof.box((.21*k,.233+j*.038,.446),(.081,.01,.012),mat(CREAM,.42,1))
        roof.box((0,.26,.448),(.072,.02,.016),mat(GOLD,.34,1))
    elif kind=="shop":
        # Striped canvas awning over display cases and the street entrance.
        for i in range(-5,6):
            tone=trim if i%2 else MILK
            entrance.box((i*.121,.461,.548),(.061,.037,.186),tone,.013,rot(.32,"X"))
            entrance.ball((i*.121,.383,.697),(.061,.063,.036),tone,8)
        for i in (-1,1):
            floor.box((i*.31,.093,.439),(.28,.062,.07),0xffc856,.024)
            roof.box((i*.363,.149,-.062),(.273,.13,.383),0xf58764,.051)
        roof.box((0,.264,.389),(.392,.196,.094),trim,.046)
        roof.torus((0,.286,.492),.124,.019,GOLD,16)
        for i in range(-1,2):roof.ball((.12*i,.303,.517),.05,mat(MILK,.41,.89),9)
    elif kind=="bank":
        # Fluted portico and a gilt coin set into the pediment.
        for i in (-3,-1,1,3):
            x=i*.186
            entrance.rod((x,.062,.571),(x,.541,.571),.052,MILK,10,.046)
            entrance.box((x,.089,.572),(.071,.057,.071),CREAM)
            entrance.box((x,.53,.572),(.077,.031,.073),GOLD)
            floor.box((x,.18,.475),(.026,.175,.039),MILK)
        roof.box((0,.074,.045),(.761,.055,.611),trim,.021)
        for d in (-1,1):roof.box((.352*d,.245,.519),(.411,.053,.165),MILK,.023,rot(-d*.379))
        roof.rod((0,.217,.513),(0,.217,.65),.164,mat(GOLD,.23),16)
        roof.box((0,.22,.668),(.024,.088,.02),MILK)
        roof.ball((0,.082,-.124),(.521,.301,.468),mat(trim,.32),14)
    elif kind=="factory":
        entrance.box((0,.223,.445),(.312,.192,.046),0x29536d,.031)
        for i in range(4):entrance.box((0,.1+i*.081,.493),(.295,.016,.013),CHROME)
        for i in (-1,1):
            roof.rod((i*.314,.071,-.212),(i*.314,.829,-.212),.131,trim,12,.095)
            for y in (.45,.636):roof.rod((i*.314,y,-.212),(i*.314,y+.092,-.212),.115,MILK,12)
            roof.rod((i*.314,.78,-.212),(i*.314,.861,-.212),.137,INK,12)
        for j in range(-1,2):
            roof.box((j*.436,.103,.274),(.216,.109,.191),GLASS)
            roof.box((j*.436,.223,.274),(.247,.04,.219),0x376688,.019,rot(-.295))
    elif kind=="spire":
        for sign in (-1,1):
            entrance.box((.629*sign,.37,.397),(.048,.357,.106),GOLD,.034)
            floor.box((.467*sign,.199,.457),(.025,.173,.045),GOLD)
        for j in range(3):
            roof.box((0,.077+.147*j,-.041),(.58-j*.133,.09,.415-j*.076),trim if j!=1 else 0x456fbd,.05)
        roof.rod((0,.428,0),(0,1.058,0),.044,GOLD)
        roof.rod((0,.71,0),(0,.786,0),.27,0xff9339)
        roof.ball((0,.769,0),(.243,.187,.243),mat(0xffd244,.17,.76),16)
        roof.ball((0,1.056,0),.067,mat(MILK,.39,1),10)
    return entrance,floor,roof

def streetlife():
    for id in range(4):
        a=Part(f"walker{id}")
        jacket=[0xf45e34,0x348cc9,0xffc628,0x8760cf][id]
        hair=[0x67391c,0x182337,0xf5983c,0x723b28][id]
        a.ball((0,.273,0),(.114,.152,.079),jacket,10)
        a.ball((0,.447,0),(.115,.128,.104),0xffc792,12)
        a.ball((0,.506,-.013),(.128,.099,.124),hair,10)
        a.torus((0,.369,0),.084,.017,CREAM,9,rot(pi/2,"X"))
        if id==1:a.ball((0,.548,.071),(.131,.033,.146),0x116493,10)
        if id==3:a.ball((0,.558,-.12),.086,hair,8)
        for sign in (-1,1):
            a.ball((.047*sign,.453,.097),.014,INK,6)
    a=Part("sleeve")
    a.rod((0,0,0),(0,-.118,0),.031,CREAM,7)
    a.ball((0,-.14,0),.032,0xffc792,8)
    leg=Part("boot")
    leg.rod((0,.02,0),(0,-.119,0),.039,0x204568,7)
    leg.box((0,-.139,.022),(.04,.041,.061),0x6e392a,.019)
    maple=Part("maple")
    maple.rod((0,0,0),(0,.72,0),.081,WOOD,10,.046)
    for k in range(4):
        a=k*TAU/4
        maple.ball((.178*cos(a),.645+.082*(k%2),.178*sin(a)),(.214,.239,.219),[0xe95835,0xf27532,0xf8a641,0xe88a21][k],12)
    maple.ball((0,.936,0),(.284,.326,.287),0xffbb38,14)
    pot=Part("planter")
    pot.box((0,.064,0),(.392,.073,.179),0xb75632,.044)
    for j in range(-2,3):
        pot.ball((.138*j,.152,0),(.117,.13,.159),0x2a9153 if j%2 else 0x56c954,10)
        pot.ball((.14*j,.252,.075),.055,0xff7089 if j%2 else 0xffea9a,8)
    seat=Part("bench")
    for k in range(3):
        seat.box((0,.225,.096*k-.073),(.397,.023,.041),0xc5783e,.009)
    for k in range(2):seat.box((0,.342+.083*k,-.118),(.401,.03,.03),0xd48244)
    for s in (-1,1):
        seat.box((s*.289,.122,0),(.036,.12,.099),0x225363)
        seat.box((s*.289,.32,-.129),(.033,.132,.021),0x225363)
    cover=Part("drain")
    cover.rod((0,0,0),(0,.01,0),.106,INK,14)
    for k in (-1,0,1):cover.box((.043*k,.011,0),(.01,.002,.065),0x6b889a)
    palm=Part("palm")
    palm.rod((0,0,0),(.178,1.039,0),.089,WOOD,10,.061)
    for j in range(9):
        r=rot(j*TAU/9,"Y")
        p=V((.17,1.029,0))
        palm.ball(p+r@V((.264,.045,0)),(.352,.076,.115),0x3ec370 if j%2 else 0x0b9865,10,r@rot(-.176))
        palm.ball(p+r@V((.506,-.065,0)),(.198,.049,.083),0x80c953,8,r@rot(-.685))
    for i in (-1,1):palm.ball((.169,1.036,.111*i),.083,0xfbc53f,9)

def street():
    tree=Part("linden")
    tree.rod((0,0,0),(0,.792,0),.096,WOOD,12,.061)
    for i in range(5):
        a=i*TAU/5
        x,z=cos(a),sin(a)
        tree.rod((0,.35,0),(.235*x,.797,.235*z),.056,WOOD,8,.033)
        tree.ball((.223*x,.743+.051*(i%2),.223*z),(.21,.297,.221),[0x299c64,0x43b761,0x58bd6a][i%3],12)
    tree.ball((0,1.03,0),(.331,.335,.305),0x76ca63,16)
    for j in range(7):
        a=TAU*j/7
        tree.ball((.307*cos(a),.94+.06*sin(a*2),.307*sin(a)),(.09,.113,.085),0x86d35f,8)
    paving=Part("paving")
    paving.box((0,.109,0),(.45,.048,.222),0xe8cb9b,.016)
    for k in range(3):
        paving.box((-.302+k*.302,.166,.163),(.147,.046,.074),0xfff1cd,.013)
        paving.box((-.302+k*.302,.16,-.057),(.147,.017,.128),0xf8d9a7)
    for i in (-1,1):
        paving.box((.312*i,.172,.026),(.061,.013,.028),0xdcb887)
    crosswalk=Part("zebra")
    for j in range(-3,4):crosswalk.box((0,.011,.117*j),(.19,.009,.038),MILK)
    canal=Part("embankment")
    canal.box((0,.18,0),(.5,.074,.098),0xc38762)
    canal.box((0,.155,.096),(.5,.068,.023),0x368a9f)
    for j in (-1,1):
        canal.box((j*.248,.285,0),(.242,.046,.121),0xffdc9c,.023)
        canal.box((j*.248,.211,.091),(.24,.029,.018),0xdf9865)
    canal.rod((0,.284,0),(0,.519,0),.024,0x15667a,8)
    canal.rod((-.5,.48,0),(.5,.48,0),.02,0x337b87,7)
    canal.ball((0,.533,0),.044,GOLD,8)
    bridge=Part("bridge")
    for sign in (-1,1):
        for z in (-.9,.9):
            bridge.box((.416*sign,.499,z),(.172,.293,.148),0xa63831,.052)
        for k in range(9):
            a=-1.68+k*.42
            y=1.092-.086*a*a
            bridge.rod((.561*sign,.77,a),(.561*sign,y,a),.038,0xb93227,8)
            bridge.ball((.561*sign,y,a),.056,GOLD,8)
            if k:
                bridge.rod((.561*sign,y,a),(.561*sign,1.092-.086*(a-.42)**2,a-.42),.042,0xe2422e,8)
    for j in range(-8,9):
        z=j*.191
        bridge.box((0,.719-.081*z*z,z),(.582,.062,.098),0xf6753d if j%2 else 0xff995a,.017,rot(.162*z,'X'))
    shade=Part("shade")
    shade.ball((0,0,0),(.5,.003,.5),mat(0x30445c,.96),12)
    lamp=Part("lantern")
    lamp.rod((0,.02,0),(0,.63,0),.029,0x123b53)
    lamp.rod((0,0,0),(0,.173,0),.068,0x0a4a61,10,.042)
    lamp.rod((0,.62,0),(0,.79,0),.079,mat(0xffdc86,.22,1),9,.11)
    lamp.rod((0,.799,0),(0,.91,0),.141,0x116181,10,.034)
    lamp.ball((0,.921,0),.036,GOLD,8)
    ripple=Part("ripple")
    for i in range(2):
        for j in range(5):
            a=-.26+.104*j
            ripple.rod((a,0,.04*sin(j*1.3)+.11*i),(a+.104,0,.04*sin((j+1)*1.3)+.11*i),.012,0xb0f6fa,5)



def transit():
    # A common turquoise-and-cream livery joins the three modes of travel.
    blue,ink,teal=0x2463c8,0x193659,0x08aeac
    pane=mat(0x2d7796,.23,.43)
    lit=mat(0xffdf81,.35,1)
    a=Part('metroGate')
    a.box((0,.09,0),(.76,.08,.477),CREAM,.058)
    for i in (-1,1):
        a.box((i*.598,.418,0),(.063,.368,.384),teal,.043)
        a.rod((i*.45,.19,.51),(i*.45,.45,-.14),.036,GOLD)
    for k in range(4):a.box((0,.152+k*.057,.29-k*.155),(.425,.061,.082),0x547786)
    a.box((0,.832,0),(.776,.105,.482),teal,.085)
    a.box((0,.968,-.071),(.676,.068,.331),pane,.06)
    a.rod((0,.897,.411),(0,.897,.569),.269,ink,20)
    for j in (-1,1):
        a.box((j*.12,.91,.575),(.027,.119,.023),MILK)
        a.box((j*.061,.948,.575),(.026,.097,.024),MILK,R=rot(j*-.59))

    a=Part('metroCoach')
    a.box((0,.38,0),(1.04,.354,.375),MILK,.132)
    a.box((0,.471,0),(1.046,.154,.395),pane,.087)
    a.box((0,.23,0),(1.035,.071,.386),teal,.05)
    a.box((0,.728,0),(.788,.053,.332),0xb9ced6,.041)
    for j in (-1,1):
        for x in (-.855,-.548,-.269,.269,.548,.855):
            a.box((x,.478,.392*j),(.028,.164,.013),ink)
        for x in (-.71,.71):a.rod((x,.108,j*.287),(x,.108,j*.377),.113,ink,12)
        a.ball((1.049,.265,.223*j),.065,lit,9)
    a=Part('trainDoor')
    a.box((0,0,0),(.137,.296,.021),teal,.014)
    a.box((0,.105,0),(.106,.119,.031),ink,.013)
    a.box((0,-.089,0),(.028,.055,.032),lit)

    a=Part('station')
    a.box((0,.047,0),(1.94,.086,.466),0x70a6b8,.028)
    a.box((0,.135,.345),(1.921,.013,.055),GOLD)
    for i in range(-3,4):
        a.rod((i*.59,.096,-.33),(i*.59,1.262,-.33),.056,teal)
        a.box((i*.59,1.25,-.045),(.28,.065,.448),0x36bcc5,.046)
        a.box((i*.59,1.176,.227),(.211,.028,.033),lit)
    a.box((0,.828,-.232),(.597,.184,.05),ink,.028)
    for i in (-1,0,1):a.box((i*.258,.828,-.169),(.1,.029,.016),lit)
    a=Part('tunnelLight')
    a.rod((0,0,-.524),(0,.688,-.524),.041,ink)
    a.rod((0,.687,-.524),(0,.92,-.524),.061,lit)
    a.box((0,.038,0),(.081,.034,.501),0x775440)

    a=Part('terminal')
    a.box((0,.068,0),(.824,.059,.467),0xb6c6c6,.027)
    a.box((0,.358,0),(.647,.271,.386),pane,.03)
    for j in range(-3,4):a.box((j*.192,.347,.384),(.024,.244,.031),CREAM)
    a.box((0,.63,0),(.792,.085,.478),MILK,.065,R=rot(.083))
    a.box((-.383,.77,.007),(.107,.612,.098),CREAM,.029)
    a.rod((-.383,1.09,0),(-.383,1.39,0),.211,blue,12,.29)
    a.rod((-.383,1.188,0),(-.383,1.341,0),.27,pane,12,.29)
    a.rod((-.383,1.366,0),(-.383,1.432,0),.322,MILK,16)
    a.rod((-.383,1.4,0),(-.383,1.73,0),.033,ink)
    a.ball((-.383,1.74,0),.056,lit,8)
    a.box((.35,.778,0),(.239,.035,.279),blue,.019)

    a=Part('jet')
    a.hull([(-1.65,.154,.069,.09),(-1.22,.108,.156,.169),(-.781,.041,.269,.249),
            (.856,.042,.28,.256),(1.258,.036,.218,.207),(1.47,-.018,.106,.131),(1.529,-.021,.041,.04)],mat(MILK,.28),.98)
    a.box((-1.337,.407,0),(.18,.357,.056),blue,.045,rot(.45))
    for j in (-1,1):
        a.box((-.223,.028,j*.821),(.298,.052,.924),MILK,.049,rot(-j*.31,'Y'))
        a.box((-.484,.036,j*1.654),(.303,.065,.122),teal,.036)
        a.box((-1.302,.195,j*.295),(.142,.035,.418),blue,.033,rot(-j*.4,'Y'))
        a.rod((-.16,-.124,j*.697),(.337,-.124,j*.697),.141,blue,16)
        a.rod((.32,-.124,j*.697),(.36,-.124,j*.697),.119,ink,16)
        a.box((1.174,.181,j*.12),(.128,.042,.086),ink,.029,rot(-.23))
        for k in range(8):a.ball((.83-k*.218,.122,j*.243),(.053,.053,.022),pane,8)
        a.ball((-.523,.113,j*1.683),.046,lit,7)

    a=Part('dock')
    a.box((0,.051,0),(.79,.086,.483),0xd5a676,.029)
    for i in (-1,1):
        a.rod((i*.554,.087,-.16),(i*.554,.979,-.16),.057,0xf19c30)
        a.box((i*.381,.372,.191),(.297,.166,.184),teal if i<0 else 0xd74c37,.019)
        for j in range(-2,3):a.box((i*.381+j*.103,.372,.38),(.013,.166,.016),CREAM)
    a.box((0,1.035,-.16),(.784,.073,.112),GOLD,.029)
    a.rod((.205,.979,-.135),(.205,.66,-.135),.021,ink)
    a.torus((.205,.623,-.135),.072,.019,ink,10)
    a.box((-.51,.88,.01),(.139,.14,.156),pane)
    a=Part('liner')
    a.hull([(-1,.23,.138,.297),(-.828,.186,.179,.44),(.675,.218,.212,.477),
            (1.134,.284,.143,.053)],mat(0xde472d,.42),.67)
    a.box((-.088,.395,0),(.933,.053,.461),CREAM,.042)
    a.box((-.205,.556,0),(.646,.176,.364),MILK,.045)
    for j in (-1,1):
        for i in range(-3,3):a.box((i*.186-.081,.573,.369*j),(.065,.082,.018),pane,.01)
        a.rod((-.612,.67,.187*j),(-.612,1.14,.187*j),.103,ink)
        a.rod((-.612,.938,.187*j),(-.612,1.034,.187*j),.117,GOLD)
    a.box((.136,.826,0),(.353,.123,.324),pane,.038)
    a.box((.136,.983,0),(.383,.038,.367),MILK)
    a=Part('depot')
    a.box((0,.353,0),(.612,.329,.411),0xf5ac45,.066)
    for sign in (-1,1):
        a.box((sign*.275,.317,.416),(.212,.29,.016),blue)
        for j in range(4):a.box((sign*.275,.11+j*.12,.448),(.201,.016,.014),CREAM)
        a.box((sign*.323,.777,0),(.354,.066,.483),ink,.036,rot(-sign*.38))
    a=Part('junction')
    a.rod((0,0,0),(0,1.137,0),.048,ink)
    for i in range(3):a.ball((0,1.123-.152*i,.035),.073,[0xff5434,0xffbc23,teal][i],10)
    a.box((0,.963,0),(.123,.259,.042),ink,.034)
    a=Part('crane')
    for j in (-1,1):
        a.box((.318*j,.926,0),(.042,.984,.062),GOLD,R=rot(j*.141))
        a.box((-.006,.967,j*.175),(.048,.976,.041),0xfd8531,R=rot(-j*.101,'X'))
    a.box((.42,1.92,0),(1.41,.092,.113),GOLD,.022)
    a.box((-.763,1.767,0),(.22,.164,.198),ink)
    a.box((.348,1.662,0),(.208,.174,.176),pane,.019)
    a.rod((1.452,1.84,0),(1.452,.919,0),.018,ink)
    a.box((1.452,.796,0),(.28,.131,.16),0xec493e)
    a=Part('pilot')
    a.ball((0,.41,0),(.143,.127,.136),0xffb36c,12)
    a.rod((0,.106,0),(0,.347,0),.106,blue)
    a.ball((0,.525,0),(.155,.072,.146),GOLD,10)
    a=Part('limb')
    a.rod((0,0,0),(0,-.166,0),.036,ink,7)

for LOD in [False,True]:
    transit()
    wheelset()
    foundation()
    street()
    streetlife()
    for ident in range(8):
        character(ident)
        car(ident)
    facade("house",0xffd18c,0xf55c36)
    facade("hotel",0xffcb89,0x19afa4)
    facade("shop",0xffeab3,0xf54d54)
    facade("bank",0xffdb8a,0x108481)
    facade("factory",0xf48850,0xd94428)
    facade("spire",0xffe7bf,0x30416a)
export()
