"""Dock mesh in centimetres. UVs describe physical grain direction, board size and finish."""
import math
from random import Random
import unreal as u
from quay_layout import NEAR_LAMPS_Y

# Surface IDs used by Timber.hlsl.
DECK, GIRDER, POST, END, IRON, HEMP, SPIKE = range(7)
X,Y,Z = (1,0,0),(0,1,0),(0,0,1)
def sub(a,b):
    return tuple(i-j for i,j in zip(a,b))
def dot(a,b):
    return sum(i*j for i,j in zip(a,b))
def cross(a,b):
    x,y,z=a
    i,j,k=b
    return (y*k-z*j,z*i-x*k,x*j-y*i)
def unit(a):
    n=math.sqrt(dot(a,a))
    return tuple(v/n for v in a)
def offset(p,axis,d):
    return tuple(i+j*d for i,j in zip(p,axis))

class Joinery:
    def __init__(self,seed):
        self.rand=Random(seed)
        self.pts,self.normals,self.uv,self.dims,self.info,self.tri=[],[],[],[],[],[]

    def face(self,points,coords,dims,kind,seed,out):
        # UE front faces have clockwise winding. Duplicate vertices at hard edges.
        normal=unit(cross(sub(points[1],points[0]),sub(points[2],points[0])))
        reverse=dot(normal,out)>0
        if not reverse:
            normal=tuple(-x for x in normal)
        base=len(self.pts)
        for p,uv in zip(points,coords):
            self.pts.append(u.Vector(*p))
            self.normals.append(u.Vector(*normal))
            self.uv.append(u.Vector2D(uv[0]/256.,uv[1]/256.))
            self.dims.append(u.Vector2D(dims[0]/256.,dims[1]/256.))
            self.info.append(u.Vector2D(kind,seed))
        for i in range(1,len(points)-1):
            a,b=base+i,base+i+1
            self.tri.append(u.IntVector(base,b,a) if reverse else u.IntVector(base,a,b))

    def board(self,c,axis,across,length,width,depth,bevel,kind):
        # Two inset rings form rounded-over lips that reflect the actual lamps.
        r=self.rand
        seed=r.random()
        third=cross(axis,across)
        def corner(i,j,k):
            return offset(offset(offset(c,axis,i),across,j),third,k)
        L,W,H=length*.5,width*.5,depth*.5
        ring=[]
        for z,b in [(-H,bevel*.55),(-H+bevel*.55,0),(H-bevel,0),(H,bevel)]:
            ring.append([corner(x*(L-b),y*(W-b),z) for x,y in ((-1,-1),(1,-1),(1,1),(-1,1))])
        def surface(ps,id,a,d,w,h):
            uv=[(dot(sub(p,c),a)+.5*w,dot(sub(p,c),d)+.5*h) for p in ps]
            self.face(ps,uv,(w,h),id,seed,
                      sub(tuple(sum(v)/len(ps) for v in zip(*ps)),c))
        for t in [0,3]:
            surface(ring[t],kind,axis,across,length,width)
        for i in range(4):
            j=(i+1)%4
            end=i%2
            for k in range(3):
                ps=[ring[k][i],ring[k][j],ring[k+1][j],ring[k+1][i]]
                face_type=END if end and kind!=IRON else kind
                surface(ps,face_type,across if end else axis,third,width if end else length,depth)

    def cylinder(self,c,radius,depth,kind,axis=Z,n=12,lip=0.35):
        # End grain and bark use different projections. Iron caps and spikes share the profile.
        seed=self.rand.random()
        a=Y if axis==Z else Z
        b=cross(axis,a)
        lip=min(lip,depth*.42)
        ring=[]
        for z,rad in [(-depth*.5,radius),(depth*.5-lip,radius),(depth*.5,radius-lip)]:
            ring.append([offset(offset(offset(c,axis,z),a,rad*math.cos(math.tau*i/n)),b,
                                rad*math.sin(math.tau*i/n)) for i in range(n)])
        for i in range(n):
            j=(i+1)%n
            out=sub(ring[1][i],c)
            for k,(h0,h1) in enumerate([(0,depth-lip),(depth-lip,depth)]):
                ps=[ring[k][i],ring[k][j],ring[k+1][j],ring[k+1][i]]
                w=math.tau*radius
                left,right=i*w/n,(i+1)*w/n
                self.face(ps,[(h0,left),(h0,right),(h1,right),(h1,left)],(depth,w),kind,seed,out)
        cap=ring[-1]
        self.face(cap,[(dot(sub(v,c),a)+radius,dot(sub(v,c),b)+radius) for v in cap],
                  (2*radius,2*radius),END if kind==POST else kind,seed,axis)

    def wrap(self,x,y,z,radius,thick,tilt):
        # Six-sided hemp laid around the pile, with UVs running along the coil.
        n,m=24,6
        seed=self.rand.random()
        def knot(i,j):
            a,b=i*math.tau/n,j*math.tau/m
            r=radius+thick*math.cos(b)
            nrm=(math.cos(a)*math.cos(b),math.sin(a)*math.cos(b),math.sin(b))
            return (x+r*math.cos(a),y+r*math.sin(a),z+tilt*math.cos(a+.5)+thick*math.sin(b)),nrm
        for i in range(n):
            for j in range(m):
                v=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]
                self.face([knot(*p)[0] for p in v],[(a*math.tau*radius/n,b*math.tau*thick/m) for a,b in v],
                          (math.tau*radius,math.tau*thick),HEMP,seed,knot(i+.5,j+.5)[1])

    def build(self,name):
        path='/Game/Study/'+name
        buf=u.GeometryScriptSimpleMeshBuffers()
        for key,val in dict(vertices=self.pts,normals=self.normals,triangles=self.tri,uv0=self.uv,
                            uv1=self.dims,uv2=self.info).items():
            buf.set_editor_property(key,val)
        dyn,_=u.GeometryScript_MeshEdits.append_buffers_to_mesh(u.DynamicMesh(),buf)
        E=u.EditorAssetLibrary
        if E.does_asset_exist(path):
            mesh=E.load_asset(path)
            _,result=u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dyn,mesh,
                    u.GeometryScriptCopyMeshToAssetOptions(enable_recompute_tangents=True),u.GeometryScriptMeshWriteLOD())
        else:
            mesh,result=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
                    dyn,path,u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_recompute_tangents=True,enable_collision=False))
        assert mesh and 'SUCCESS' in str(result).upper(),str(result)
        assert E.save_loaded_asset(mesh,False)
        u.log(f'TIMBER {name} {len(self.tri)} triangles')
        return mesh

def deck(near_x=-228):
    m=Joinery(192)
    r=m.rand
    edges=[i*(2920/84)+(r.uniform(-3,3) if abs(i)<42 else 0) for i in range(-42,43)]
    for lo,hi in zip(edges,edges[1:]):
        y=(lo+hi)/2
        width=hi-lo-r.uniform(1.38,1.84)
        cuts=[near_x+r.uniform(-1.5,1.5),228+r.uniform(-1.5,1.5)]
        if near_x<-480:
            # Staggered 2- or 3-joint planks across the extra-wide wharf keep authentic timber lengths.
            if r.random()<.55:
                cuts[1:1]=[r.choice([-330,-250])+r.uniform(-6,6),r.choice([-35,55])+r.uniform(-6,6)]
            else:
                cuts[1:1]=[r.choice([-395,-345])+r.uniform(-6,6),r.choice([-175,-110])+r.uniform(-6,6),
                           r.choice([45,95])+r.uniform(-6,6)]
        elif near_x<-300:
            # Staggered butt joints keep widened wharf planks at realistic timber lengths.
            if r.random()<.55:
                cuts[1:1]=[r.choice([-255,-175])+r.uniform(-6,6),r.choice([15,95])+r.uniform(-6,6)]
            else:
                cuts.insert(1,r.choice([-220,-130,-40])+r.uniform(-6,6))
        elif r.random()<.59:
            cuts.insert(1,r.choice([-99,0,99])+r.uniform(-5,5))
        for a,b in zip(cuts,cuts[1:]):
            h=r.uniform(-.36,0)
            m.board(((a+b)/2,y,h-5.5),X,Y,b-a-1.3,width,11,r.uniform(.8,1.45),DECK)
            for x in [a+9,b-9]:
                for side in [-1,1]:
                    if r.random()<.08:
                        continue
                    m.cylinder((x+r.uniform(-1,1),y+side*width*.27,h-.17),2.1,1.5,SPIKE,n=6)
    return m

def supports(near_x=-228):
    m=Joinery(561)
    front=(-1,0,0)
    girder_x=near_x+12
    front_post_x=near_x+26
    fender_x=near_x-5
    lamp_x=near_x+36
    for z,dy in [(-22,0),(-45,240)]:
        for y in range(-1680+dy,1681,480):
            a,b=max(y-239,-1460),min(y+239,1460)
            if b>a:
                m.board((girder_x,(a+b)/2,z),Y,Z,b-a,21,20,1.25,GIRDER)
    for x in [front_post_x,200]:
        for i,y in enumerate(range(-960,970,240)):
            # The passage pavement crosses one rear pile. Keep its submerged
            # portion and its random draws so the rest of the quay stays identical.
            drop=62 if (x,y)==(200,720) else 0
            top=m.rand.uniform(34,45)-drop
            m.cylinder((x,y,(top-154)/2),21.5,top+154,POST,n=16,lip=1.65)
            m.cylinder((x,y,top-7),22.4,6,IRON,n=16,lip=.75)
            if (i+(x>0))%3!=1:
                for j in range(3):
                    m.wrap(x,y,6-drop+j*5.1,23,2.8,2)
            else:
                m.cylinder((x,y,9-drop),22.2,5,IRON,n=16)
            if x<0:
                m.board((fender_x,y,-41),Z,Y,89,24,19,1.35,POST)
                for z in [-19,-48]:
                    m.cylinder((fender_x-9.5,y,z),3.65,3.5,SPIKE,axis=front,n=8,lip=.8)
                    for sign in [-1,1]:
                        m.cylinder((fender_x+7,y+sign*19,z),2.65,2.8,SPIKE,axis=front,n=8)
                m.board((fender_x,y,-69),Z,Y,10,26,21,.8,IRON)
    for y in NEAR_LAMPS_Y:
        m.cylinder((lamp_x,y,17),17,38,POST,n=12,lip=1.3)
        m.cylinder((lamp_x,y,28),17.6,5,IRON)
    return m
