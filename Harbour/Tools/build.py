"""Build editable Unreal assets and a level. Only writes /Game/Study."""
from pathlib import Path
from math import sin, cos, radians, degrees, atan2, hypot
import random
import unreal as u

random.seed(151)
V, R = u.Vector, u.Rotator
M, P = u.MaterialEditingLibrary, u.MaterialProperty
assets = u.AssetToolsHelpers.get_asset_tools()
lib = u.EditorAssetLibrary
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
root = '/Game/Study'
art = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'SourceArt'

def prop(o, **values):
    for name, value in values.items():
        o.set_editor_property(name, value)
    return o

def expr(kind, x=-450, y=0, **values):
    return prop(M.create_material_expression(mat, getattr(u, 'MaterialExpression'+kind), x, y), **values)

def link(e, dest):
    assert M.connect_material_property(e, '', getattr(P, 'MP_'+dest)), dest

def wire(a, b, channel):
    assert M.connect_material_expressions(a, '', b, channel), channel

def start(name, masked=False):
    global mat
    path = root + '/M_' + name
    if lib.does_asset_exist(path):
        mat = lib.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat = assets.create_asset('M_'+name, root, u.Material, u.MaterialFactoryNew())
    if masked:
        prop(mat, blend_mode=u.BlendMode.BLEND_MASKED, two_sided=True)
    return mat

def finish():
    # The game compiles shaders on first load. The authoring commandlet has no GPU.
    lib.save_loaded_asset(mat, False)
    return mat

def custom(code, dim, y=0, **inputs):
    node = expr('Custom', -550,y,code=code, output_type=getattr(u.CustomMaterialOutputType, 'CMOT_FLOAT'+('' if dim==1 else str(dim))),
                inputs=[prop(u.CustomInput(),input_name=k) for k in inputs])
    for k,v in inputs.items():
        wire(v,node,k)
    return node

def colour(rgb, y=0):
    return expr('Constant3Vector',-300,y,constant=u.LinearColor(*rgb,1))

def simple(name, rgb, rough=.68, glow=0, metal=0, texture=''):
    start(name)
    if texture:
        grain = '''
        float3 q = floor(W * 0.42);
        float speck = frac(sin(dot(q,float3(43.13,31.73,16.67)))*7385.16);
        float stripe = sin(W.y*0.026+sin(W.x*0.25)+3.0*sin(W.y*0.007)+2*W.z+0.69*W.x);
        float knot = sin(W.x*2.47 + 1.9*stripe + W.z*0.4);
        return Tint * (0.78+0.28*speck + ''' + ('.22*stripe+.12*knot' if texture=='wood' else '.10*sin(dot(q,float3(2.1,1.36,2.12)))') + ');'
        link(custom(grain,3,W=expr('WorldPosition',-1080),Tint=colour(rgb,170)),'BASE_COLOR')
    else:
        link(colour(rgb),'BASE_COLOR')
    link(expr('Constant',-250,260,r=rough),'ROUGHNESS')
    if metal:
        link(expr('Constant',-250,340,r=metal),'METALLIC')
    if glow:
        link(colour([x*glow for x in rgb],480),'EMISSIVE_COLOR')
    return finish()

def character(name, phase, width, flip=False):
    path = root + '/' + name
    if not lib.does_asset_exist(path):
        task = prop(u.AssetImportTask(),filename=str(art/(name+'.png')),destination_path=root,
                    automated=True,save=True,replace_existing=True, factory=u.TextureFactory())
        assets.import_asset_tasks([task])
    tex = lib.load_asset(path)
    assert tex, name
    prop(tex, filter=u.TextureFilter.TF_NEAREST,mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
         compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON, never_stream=True)
    lib.save_loaded_asset(tex,False)
    start(name+('_west' if flip else ''),True)
    sample = expr('TextureSample',-430,0,texture=tex)
    # Project onto the dock's right and up axes independent of the plane's authored UVs.
    anim=custom("""
        float2 uv = saturate(float2(0.5,0.5) + (W.yz-Centre.yz)*float2(1,-1)/%d.0);
        float f = fmod(floor(t * 7.0 + %d),8.0);
        return float2((clamp(%s,0.005,0.995) + f)/8.0,uv.y);
        """ % (width,phase,'1.0-uv.x' if flip else 'uv.x'),2,
                W=expr('WorldPosition',-1100),Centre=expr('ObjectPositionWS',-1100,140),t=expr('Time',-1100,290))
    wire(anim,sample,'UVs')
    link(sample,'BASE_COLOR')
    assert M.connect_material_property(sample,'A',P.MP_OPACITY_MASK)
    fill=expr('Multiply',-215,330,const_b=.50)
    wire(sample,fill,'A')
    link(fill,'EMISSIVE_COLOR')
    return finish()

def sea():
    start('TidalWater')
    p,t=expr('WorldPosition',-1160),expr('Time',-1160,270)
    waves='''
    float2 p = W.xy;
    float a = p.x*.061 + p.y*.023 + t*1.6;
    float b = p.x*.129 - p.y*.041 - t*1.37;
    float c = p.x*.26 + p.y*.05 + t*2.3 + sin(b);
    float d = sin(a)*.5 + sin(b)*.31 + sin(c)*.19;
    '''
    link(custom(waves+'''return normalize(float3(.085*sin(b)+.038*cos(c),d*.27+.07*cos(c*2.),1.));''',3,0,W=p,t=t),'NORMAL')
    link(custom(waves+'''return lerp(float3(.008,.057,.116),float3(.042,.29,.36),saturate(d*.64+.3));''',3,250,W=p,t=t),'BASE_COLOR')
    link(custom(waves+'''
    float glint = smoothstep(.6,.92,d);
    float yp = p.y + 55*d + 17*sin(c*1.55);
    float k = min(abs(yp+641), min(abs(yp-637),abs(yp-313)));
    float trail = exp(-k*.021) * smoothstep(.13,.79,d+.25*sin(c*1.7));
    return float3(.022,.061,.123)*(.7+.38*d) + glint*float3(.25,.51,.68) + trail*float3(1.64,.64,.15);''',3,500,W=p,t=t),'EMISSIVE_COLOR')
    link(expr('Constant',-240,100,r=.24),'ROUGHNESS')
    link(expr('Constant',-240,220,r=.32),'METALLIC')
    return finish()

lib.make_directory(root)
u.log('CARTYX materials')
water = sea()
sizes = [283,270,263,283,281]
people = [character(n,i*2,sizes[i]) for i,n in enumerate(['mage','rogue','paladin','knight'])]
guard = character('knight',3,sizes[4],True)
wood = [simple('Oak'+str(i),(.143*k,.071*k,.044*k),.33,texture='wood') for i,k in enumerate([.65,.8,.91,1,1.12])]
stone = [simple('Stone'+str(i),(.203*k,.221*k,.27*k),.65,texture='stone') for i,k in enumerate([.72,.94,1.12])]
contact=simple('Contact',(.008,.006,.014),1)
iron=simple('Iron',(.048,.065,.10),.28,metal=.62)
brass=simple('Brass',(.67,.32,.068),.29,metal=.52)
slate=simple('Slate',(.036,.112,.19),.4)
banner=simple('Velvet',(.027,.064,.225),.8)
light=simple('Pane',(1,.46,.12),.18,6.2)
windows=simple('Candle',(1,.49,.175),.22,1.7)
blue=simple('Arcane',(.012,.63,1),.24,7)
sky=simple('Distance',(.032,.076,.23),1,.65)

u.log('CARTYX waterfront')
level_path=root+'/Harbour'
if lib.does_asset_exist(level_path):
    assert levels.load_level(level_path)
    # Preserve hand-placed actors outside the generated set.
    actors.destroy_actors([a for a in actors.get_all_level_actors() if a.get_actor_label().startswith('Dock_')])
else:
    assert levels.new_level(level_path)
shapes={n:lib.load_asset('/Engine/BasicShapes/'+n) for n in ('Cube','Plane','Cylinder','Cone','Sphere')}
index=0

def spawn(kind, pos, rot, label):
    global index
    index+=1
    obj=actors.spawn_actor_from_class(kind,V(*pos),R(*rot))
    obj.set_actor_label('Dock_%s_%04d'%(label,index))
    return obj

def piece(pos,size,material,shape='Cube',rot=(0,0,0),shadow=True):
    obj=spawn(u.StaticMeshActor,pos,rot,material.get_name()[2:])
    comp=obj.static_mesh_component
    comp.set_static_mesh(shapes[shape])
    comp.set_material(0,material)
    comp.set_cast_shadow(shadow)
    obj.set_actor_scale3d(V(*(s/100 for s in size)))
    return obj

def post(x,y,z,w,h,material):
    return piece((x,y,z),(w,w,h),material,'Cylinder')

def spot(pos,rgb,power,radius,shadow=False):
    obj=spawn(u.PointLight,pos,(0,0,0),'Lamp')
    c=obj.light_component
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_intensity_units(u.LightUnits.CANDELAS)
    c.set_intensity(power)
    c.set_light_color(u.LinearColor(*rgb,1))
    c.set_attenuation_radius(radius)
    c.set_source_radius(8)
    c.set_cast_shadows(shadow)

def beam(x,y,z,y2,z2,w,mat):
    piece((x,(y+y2)/2,(z+z2)/2),(w,hypot(y2-y,z2-z),w),mat,rot=(-degrees(atan2(z2-z,y2-y)),0,0))

def lantern(x,y,z):
    post(x,y,z+8,24,16,iron)
    post(x,y,z+76,9,136,iron)
    for h in [24,122,137,181]:
        post(x,y,z+h,15,4,brass)
    piece((x,y,z+160),(24,24,38),light,shadow=False)
    for dx in [-13,13]:
        for dy in [-13,13]:
            piece((x+dx,y+dy,z+160),(3,3,42),iron)
    for h in [139,181]:
        piece((x,y,z+h),(35,35,5),iron)
    piece((x,y,z+192),(51,51,23),slate,'Cone')
    post(x,y,z+205,6,10,brass)
    spot((x-23,y,z+158),(1,.41,.105),21,461)

# The walkable strip is built plank by plank. The camera looks down +X.
piece((1200,0,-100),(13000,16000,1),water,'Plane',shadow=False)
piece((7700,0,1800),(50,18000,6000),sky,shadow=False)
piece((0,0,-30),(438,2600,48),wood[0])
for i in range(18):
    x=-212.5+25*i
    join=random.randrange(-600,600)
    for a,b in [(-1260,join),(join,1260)]:
        piece((x,(a+b)/2,-5),(24.3,b-a-1,10),random.choice(wood))
for x in [-202,200]:
    for y in range(-960,970,240):
        post(x,y,-55,43,180,wood[1])
        for z in [-46,14,25]:
            post(x,y,z,45,6,iron if z!=25 else brass)
        post(x,y,35,36,2,wood[2])
piece((-218,0,-26),(15,2530,38),wood[1])
for y in [-720,-480,-240,0,240,480,720]:
    piece((-225,y,-35),(26,30,109),wood[1])
    post(-225,y,-80,34,9,iron)
for y in [-635,315]:
    lantern(161,y,0)
for y in [-635,672]:
    lantern(-192,y,36)
for x,y,d in [(80,-784,93),(78,-685,75),(88,-763,71),(-141,769,81),(134,259,48)]:
    z=93 if y==-763 else 0
    piece((x,y,z+d/2),(d,d,d),wood[0])
    for sign in [-1,1]:
        piece((x-d/2,y+sign*(d/2-4),z+d/2),(9,9,d),wood[3])
        piece((x-d/2,y,z+d/2+sign*(d/2-4)),(8,d,8),wood[3])
    beam(x-d/2-2,y-d*.4,z+d*.1,y+d*.4,z+d*.9,8,wood[2])

# Twin towers, portcullis and imperial standard.
for y in [494,935]:
    piece((253,y,218),(257,204,577),stone[0])
    for row in range(13):
        for col in [-1,0,1]:
            piece((122,y+col*69,row*39+19),(20,68,38),random.choice(stone))
    for z in [22,75,352,472,507]:
        piece((251,y,z),(295,241,19),stone[2])
    piece((250,y,587),(409,382,167),slate,'Cone')
    post(250,y,675,8,44,brass)
piece((254,715,433),(245,250,175),stone[1])
for y in range(607,834,25):
    post(156,y,352,10,146,iron)
    piece((156,y,268),(19,19,23),iron,'Cone',(0,180,0))
for z in [310,350]:
    piece((155,715,z),(17,260,11),iron)
piece((95,494,297),(5,132,324),banner)
for y in [431,557]:
    piece((91,y,297),(3,5,324),brass)
piece((91,494,322),(5,6,145),brass)
for angle in range(0,180,30):
    piece((88,494,365),(4,78 if angle%90==0 else 58,5),brass,rot=(angle,0,0))
for h in [210,233]:
    for i in range(6):
        beam(88,433+i*20,h+7*(i%2),453+i*20,h+7*((i+1)%2),5,brass)
lantern(79,612,0)

# Greystone, layered behind the channel.
for i in range(21):
    x,y=random.randint(3120,3870),i*306-3060
    h=random.randint(175,460)
    piece((x,y,h/2-125),(490,340,h+145),slate)
    for j in range(4):
        piece((x-246,y+70*j-106,h-134),(5,23,39),windows)
for i in range(11):
    y=i*245-1520
    h=438+random.randrange(70,174) if i%2==0 else 386
    piece((2870,y,h/2-100),(415,264,h),stone[0])
    piece((2870,y,h-108),(461,278,36),stone[1])
    if i%2==0:
        piece((2870,y,h+5),(522,421,196),slate,'Cone')
        post(2870,y,h+144,7,96,brass)
    else:
        for j in range(4):
            piece((2674,y+67*j-99,h-67),(40,34,58),stone[1])
    for j in range(4):
        for z in [h-212,h-325]:
            if random.random()>.18:
                piece((2660,y+59*j-89,z),(11,22,54),windows)
piece((2800,0,-54),(600,5600,110),iron)
# Break the straight seawall with rock outcrops and a lower row of dock lights.
for i in range(-33,34):
    y=i*90
    piece((2440,y,-65),(178,147,random.randrange(88,185)),random.choice([slate,wood[0],stone[0]]),rot=(random.randrange(-29,30),16,22))
    if i%4==0:
        post(2430,y,45,11,145,iron)
        piece((2430,y,119),(17,17,26),windows)
for i in range(-9,9):
    y=i*264
    for row in (0,1):
        piece((2644,y+row*64,87+row*31),(19,19,28),windows)

# Moored schooner, spars, rigging and furled sails.
for x,y,k in [(1260,-960,1),(1930,672,.73),(2450,-1950,.8)]:
    piece((x,y,-39),(240*k,642*k,121*k),wood[0])
    for h in [-24,-77]:
        piece((x-121*k,y,h),(8,643*k,6),brass)
    for i in range(-4,5):
        piece((x-121*k,y+i*63*k,-50),(7,18*k,17*k),windows)
    for side in [-1,1]:
        beam(x-39*k,y+side*270*k,-40,y+side*390*k,48,88*k,wood[0])
    piece((x,y,25),(252*k,672*k,16),iron)
    for off in [-143,102]:
        cy=y+off*k
        h=(610 if off>0 else 485)*k
        post(x,cy,h/2,14*k,h,wood[0])
        for ratio in [.5,.8]:
            piece((x,cy,h*ratio),(14,243*k,15),wood[0])
            piece((x,cy,h*ratio-21),(21,220*k,29),stone[0],rot=(2,0,0))
        for dy in [-163,163]:
            beam(x-20,cy,h,cy+dy*k,33,4,iron)

# The planes use the original eight PixelLab poses per character.
for i,(y,m) in enumerate(zip([-406,-233,-64,108,402],people+[guard])):
    size=sizes[i]
    x=[-15,8,-12,-29,8][i]
    piece((x,y,size*[.342,.342,.342,.354,.354][i]),(size,size,1),m,'Plane',(0,90,0),False)
    piece((x,y,1),(63,86,1.4),contact,'Sphere',shadow=False)
for i in range(8):
    a=i*2.4
    piece((-48+i*4,-445+sin(a)*19,119+cos(a)*22),(4,4,4),blue,'Sphere',shadow=False)
spot((-107,-486,132),(.02,.55,1),3.8,175)
spot((-124,160,230),(1,.51,.23),14,397,True)
moon=spawn(u.DirectionalLight,(0,0,1250),(0,-49,38),'Moon')
c=moon.light_component
c.set_mobility(u.ComponentMobility.MOVABLE)
c.set_light_color(u.LinearColor(.38,.58,1,1))
c.set_intensity(1.85)
fog=spawn(u.ExponentialHeightFog,(0,0,0),(0,0,0),'SeaMist')
fc=fog.get_component_by_class(u.ExponentialHeightFogComponent)
fc.set_fog_density(.086)
fc.set_start_distance(2450)
fc.set_fog_height_falloff(.12)
fc.set_fog_inscattering_color(u.LinearColor(.064,.118,.29,1))

spawn(u.PlayerStart,(-2830,0,160),(0,0,0),'Start')
cam=spawn(u.CameraActor,(-1900,0,495),(0,-11.7,0),'View')
prop(cam,auto_activate_for_player=u.AutoReceiveInput.PLAYER0)
prop(cam.camera_component,field_of_view=43.0,aspect_ratio=16/9,constrain_aspect_ratio=True)
levels.set_level_viewport_camera_info(cam.get_actor_location(),cam.get_actor_rotation(),'None')
actors.select_nothing()
assert levels.save_current_level()
u.log('CARTYX SAVED %s actors' % index)
