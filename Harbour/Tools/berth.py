"""The chapter's working berth. +Y points toward town. Dimensions in cm."""
from math import sin,cos,degrees,dist
from pathlib import Path
import unreal as u
from dock import E, M, props, root
import shipyard, fleet, harbour_fish
from timber_mesh import unit,sub,offset,Y,Z

CHANNEL=2140.
X0,Y0,HEADING,SIZE=785.,-1377.,-.227,2.32
PIVOT=(X0,Y0,HEADING,SIZE)

def world(x,y,z):
    return (X0+SIZE*(cos(HEADING)*x-sin(HEADING)*y),
            Y0+SIZE*(sin(HEADING)*x+cos(HEADING)*y),-100+SIZE*z)

def link(c):
    props(c,bounds_scale=1.8)
    for i,v in enumerate(PIVOT):
        c.set_default_custom_primitive_data_float(i,v)

def brow():
    m=shipyard.Vessel(1765)
    # Land inside the port rail opening at stations 12–14.
    end=world(-103,55,115)
    start=(188,end[1],7)
    along=unit(sub(end,start))
    length=dist(start,end)
    def pt(t,y,z):
        x,v,h=shipyard.between(start,end,t)
        return (x,v+y,h+z)
    for j in range(17):
        t=(j+.5)/17
        m.board(pt(t,0,0),along,Y,length/17-.7,107,9,1,shipyard.TEAK)
        if j%2==1:
            m.board(pt(t,0,6),along,Y,5,99,4,.65,shipyard.WALE)
    for side in (-1,1):
        b=side*49
        m.board(pt(.5,b,-6),along,Y,length,10,12,1,shipyard.OAK)
        for t in (.025,.5,.975):
            m.spar(pt(t,b,-7),pt(t,b,88),4.7,shipyard.OAK)
            m.spar(pt(t,b,79),pt(t,b,85),5.4,shipyard.BRASS)
        for t in (.025,.5):
            for z in (46,81):
                m.line(pt(t,b,z),pt(t+.475,b,z),2.4,9,shipyard.HEMP)
    def pin(i,a,b):
        for v,uv in zip(m.pts[i:],m.info[i:]):
            uv.y=max(0.,min(1.,(v.x-a[0])/(b[0]-a[0])))
    pin(0,start,end)
    for y,to in [(-2520,world(-99,-201,153)),(-245,world(-73,240,154))]:
        i=len(m.pts)
        a=(207,y,38)
        m.spar((207,y,-107),(207,y,58),13,shipyard.WALE,n=10)
        m.spar((207,y,48),(207,y,61),15,shipyard.TAR,n=10)
        m.line(a,to,3.4,54,shipyard.HEMP)
        m.line(offset(a,Z,-8),to,2.9,65,shipyard.HEMP)
        pin(i,a,to)
    return m.build('SM_ChapterBrow')

def sailor_motion(m,node,vertex):
    # Use the exact ship transform, including roll and wave filtering.
    args=dict(Vertex=vertex,Ride=node('ScalarParameter',-1320,900,parameter_name='Ride',default_value=1.),Clock=node('Time',-1350,1035),
              **harbour_fish.controls(m,harbour_fish.sea_state()))
    for i,key in enumerate(('BaseX','BaseY','Heading','Size')):
        args[key]=node('Constant',-1400,1200+i*130,r=PIVOT[i])
    path=Path(__file__).parent
    code='float2 Tile=0.,Finish=0.;\n'+(path/'Mooring.hlsl').read_text().replace('// SAMPLE_SURFACE',(path/'Swell.hlsl').read_text())
    code=code.replace('return rotated+float3(0.,0.,heave)-(Vertex-Pos);',
                      'return (rotated+float3(0.,0.,heave)-(Vertex-Pos))*Ride;')
    wave=node('Custom',-580,923,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
              inputs=[props(u.CustomInput(),input_name=k) for k in args])
    for k,v in args.items(): assert M.connect_material_expressions(v,'',wave,k)
    assert M.connect_material_property(wave,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)

def install(actors,scene,place):
    # Absolute placements allow regeneration in place without cumulative shifts.
    for name in ('Boston_LongWharf','Boston_Town','Boston_Evening'):
        scene[name].set_actor_location(u.Vector(CHANNEL,0,0),False,True)
    for name,a in scene.items():
        if name.startswith('Dock_Distance_'):
            a.set_actor_location(u.Vector(7700+CHANNEL,0,1800),False,True)
        if name.startswith('Dock_SeaMist_'):
            a.get_component_by_class(u.ExponentialHeightFogComponent).set_start_distance(4000+CHANNEL)
        if name.startswith('Boston_Lamp') and int(name[11:])>=2:
            p=a.get_actor_location()
            if p.x<CHANNEL+2000: a.set_actor_location(u.Vector(p.x+CHANNEL,p.y,p.z),False,True)
    tide=next(v for k,v in scene.items() if k.startswith('Dock_TidalWater_')).static_mesh_component
    for j in (-1,0,1):
        c=place('Channel'+str(j),tide.static_mesh,tide.get_material(0),(4835,j*4800,-100),lit=False)
        props(c,bounds_scale=1.12)
    hull=shipyard.ship(2,SIZE,loading=True).build('SM_ChapterFreighter')
    c=place('Merchant',hull,E.load_asset(root+'/M_MooredVessel'),(X0,Y0,-100),(SIZE,)*3)
    c.get_owner().set_actor_rotation(u.Rotator(0,0,degrees(HEADING)),False)
    props(c,lighting_channels=u.LightingChannels(True,False,False))
    link(c)
    c=place('Brow',brow(),fleet.ship_material('M_ChapterBrow',True))
    props(c,lighting_channels=u.LightingChannels(True,False,False))
    link(c)
    # Alternate the same load between two real, shadow-casting cargo positions.
    # The deck copy takes its wave motion from the hull. While the porter has it,
    # both meshes are hidden and the box is part of his carrying poses.
    parcel=shipyard.Vessel(188)
    parcel.box((0,0,31),(63,68,62),shipyard.TEAK)
    for side in (-1,1):
        parcel.box((0,side*29,31),(69,8,65),shipyard.OAK)
        parcel.box((-33,0,31+side*26),(6,69,7),shipyard.WALE)
    parcel.spar((-36,-29,6),(-36,29,57),4,shipyard.OAK,n=4)
    mesh=parcel.build('SM_ChapterParcel')
    for tag,loc in [('PierFreight',(45,-1010,1)),('DeckFreight',(708,-1389,166))]:
        if tag=='PierFreight':
            for uv in parcel.info: uv.y=0.
            c=place(tag,parcel.build('SM_ChapterPierParcel'),E.load_asset(root+'/M_ChapterBrow'),loc)
        else:
            c=place(tag,mesh,E.load_asset(root+'/M_MooredVessel'),loc)
        props(c.get_owner(),tags=[tag])
        props(c,lighting_channels=u.LightingChannels(True,False,False))
        link(c)
    # Persist foot positions in the map so runtime never duplicates hull geometry.
    for i,(x,y,z) in enumerate([(-61,-151,118),(-78,-23,111),(-56,118,114),(-38,254,129)]):
        foot=actors.spawn_actor_from_class(u.TargetPoint,u.Vector(*world(x,y,z)))
        foot.set_actor_label('Chapter_Sailor'+str(i))
        props(foot,tags=['Deckhand'+str(i)])
