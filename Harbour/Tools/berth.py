"""The chapter's working berth. +Y points toward town. Dimensions in cm.
Moors the EXACT same hybrid 3D Medieval Galleon from the Title Screen (carved 856K-tri Meshy
hull + Retina-grade turned oak masts/yards/3D helm wheel + cylindrical hemp shrouds/ratlines +
furled aged linen harbor sails) alongside Long Wharf, synchronized with the gangplank & crew."""
from math import sin,cos,degrees,dist,radians
from pathlib import Path
import unreal as u
from dock import E, M, props, root
import shipyard, fleet, harbour_fish, sky, title_rigging
from timber_mesh import unit,sub,offset,Y,Z

CHANNEL=2140.
X0,Y0,HEADING,SIZE=785.,-1377.,-.227,2.32
PIVOT=(X0,Y0,HEADING,SIZE)

# Placement of the Title Screen hybrid galleon at Long Wharf so its REAL sunken waist oak floor
# (lx=+12, ly=-22, lz=-54.2) sits at Z = +104 cm and meets SM_ChapterBrow cleanly with zero floating!
BERTH_X,BERTH_Y=866.0,-1121.0
BERTH_SCALE=11.8
BERTH_WATERLINE=-71.5
BERTH_BASE_Z=-100.0-BERTH_WATERLINE*BERTH_SCALE  # +743.7 cm
BERTH_YAW_DEG=-90.0+degrees(HEADING)             # -103.006 deg

SHIP_PKG='/Game/Study/TitleShip/Meshy_AI_Medieval_ship_1_20260426_texture'
SHIP_MESH_PATH=SHIP_PKG+'/StaticMeshes/Meshy_AI_Medieval_ship_1_20260426_texture'
SHIP_TEX_BASE =SHIP_PKG+'/Textures/Meshy_AI_Medieval_ship_1_20260426_texture_texture_0'
SHIP_TEX_ORM  =SHIP_PKG+'/Textures/Meshy_AI_Medieval_ship_1_20260426_texture_texture_1'
SHIP_TEX_NORM =SHIP_PKG+'/Textures/Meshy_AI_Medieval_ship_1_20260426_texture_texture_2'

def world(x,y,z):
    return (X0+SIZE*(cos(HEADING)*x-sin(HEADING)*y),
            Y0+SIZE*(sin(HEADING)*x+cos(HEADING)*y),-100+SIZE*z)

def ship_world(lx,ly,lz):
    """Transform Meshy ship-local coordinates (bow=-X, port=-Y, up=+Z) into BostonChapter world cm."""
    yr=radians(BERTH_YAW_DEG)
    cy,sy=cos(yr),sin(yr)
    return (BERTH_X+BERTH_SCALE*(cy*lx-sy*ly),
            BERTH_Y+BERTH_SCALE*(sy*lx+cy*ly),
            -100.0+BERTH_SCALE*(lz-BERTH_WATERLINE))

def link(c):
    props(c,bounds_scale=2.2)
    for i,v in enumerate(PIVOT):
        c.set_default_custom_primitive_data_float(i,v)

def _mooring_wpo(m,node,with_pennant=False,aux_node=None,uv_node=None):
    """Wire Mooring.hlsl + Swell.hlsl GPU wave heave/pitch/bank onto any moored ship material
    so hull, masts, rigging, furled sails, gangplank, cargo & boarding characters move as one!"""
    wpos=node('WorldPosition',-1380,820,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    args=dict(Vertex=wpos,Clock=node('Time',-1380,960),**harbour_fish.controls(m,harbour_fish.sea_state()))
    for i,key in enumerate(('BaseX','BaseY','Heading','Size')):
        args[key]=node('Constant',-1420,1120+i*115,r=PIVOT[i])
    path=Path(__file__).parent
    prefix='float2 Tile=0.,Finish=0.;\n'
    if with_pennant and aux_node and uv_node:
        args['UV']=uv_node
        args['Aux']=aux_node
        # Reuse Mooring.hlsl's built-in flag flutter when Aux.x > 0.5 (crimson masthead pennants!)
        prefix='float2 Tile=UV; float2 Finish=float2(Aux.x>0.5?6.:0.,0.);\n'
    code=prefix+(path/'Mooring.hlsl').read_text().replace('// SAMPLE_SURFACE',(path/'Swell.hlsl').read_text())
    wave=node('Custom',-560,900,code=code,description='BerthMooringMotion',
              output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
              inputs=[props(u.CustomInput(),input_name=k) for k in args])
    for k,v in args.items():
        assert M.connect_material_expressions(v,'',wave,k),k
    assert M.connect_material_property(wave,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)

def _build_berth_materials(sky_mpc):
    """Create moored BostonChapter variants of the exact Title Screen ship materials with Mooring.hlsl WPO,
    never-streamed 2K textures, crisp T_SaltOak wood relief, and MPC_BostonSky AmbientTint bounce so
    every carved plank, rope strand, mast hoop & furled sail reads razor-sharp at every time of day!"""
    vec=u.CustomMaterialOutputType.CMOT_FLOAT3
    one=u.CustomMaterialOutputType.CMOT_FLOAT1
    tex_oak=E.load_asset(root+'/T_SaltOak')
    assert tex_oak,'T_SaltOak missing'
    props(tex_oak,never_stream=True,lod_bias=0)

    def make_mat(name,two_sided=False,masked=False,subsurface=False,nanite=False):
        path=root+'/'+name
        if E.does_asset_exist(path):
            mat=E.load_asset(path)
            M.delete_all_material_expressions(mat)
        else:
            mat=u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
        kw=dict(two_sided=two_sided)
        if masked: kw['blend_mode']=u.BlendMode.BLEND_MASKED
        if subsurface: kw['shading_model']=u.MaterialShadingModel.MSM_SUBSURFACE
        if nanite: kw['used_with_nanite']=True
        props(mat,**kw)
        def node(kind,x,y,**kwargs):
            return props(M.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)
        return mat,node

    # 1. Carved 856K-tri Meshy Hull + T_SaltOak micro-grain + surgical OpacityMask trim + AmbientTint + Mooring WPO
    m_hull,n=make_mat('M_BerthShipMeshy',two_sided=True,masked=True,nanite=True)
    tex_base=E.load_asset(SHIP_TEX_BASE)
    tex_orm =E.load_asset(SHIP_TEX_ORM)
    tex_norm=E.load_asset(SHIP_TEX_NORM)
    assert tex_base and tex_orm and tex_norm,'Meshy ship textures missing'
    for t in (tex_base,tex_orm,tex_norm):
        props(t,never_stream=True,lod_bias=0)
        E.save_loaded_asset(t,False)
    s_base=n('TextureSample',-1050,-340,texture=tex_base)
    s_orm =n('TextureSample',-1050,-100,texture=tex_orm,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    s_norm=n('TextureSample',-1050, 140,texture=tex_norm,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    wpos=n('WorldPosition',-1380,380,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    lpos=n('TransformPosition',-1080,380,
           transform_source_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
           transform_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    assert M.connect_material_expressions(wpos,'',lpos,'')
    hull_amb=n('CollectionParameter',-1050,740,collection=sky_mpc,parameter_name='AmbientTint')
    hull_code='''
    float lx = LocalPos.x;
    float ly = LocalPos.y;
    float lz = LocalPos.z;
    // Surgical trim matching the true Meshy hull silhouette (strips 100% of melted AI masts, ropes & waist ratline stumps!)
    float cutZ = -49.2;
    if (lx < -54.0)      cutZ = -31.5 + (-54.0 - lx) * 0.40; // Bowsprit upward slope
    else if (lx < -4.0)  cutZ = lerp(-34.0, -42.0, saturate((lx + 54.0) / 50.0)); // Forecastle bow rail
    else if (lx < 4.0)   cutZ = lerp(-42.0, -49.2, saturate((lx + 4.0) / 8.0)); // Forecastle-to-waist drop
    else if (lx < 29.0)  cutZ = -49.2; // Clean sunken waist gunwale (strips melted AI ratline netting!)
    else if (lx < 43.0)  cutZ = -44.8; // Raised aft waist step rail
    else                 cutZ = lerp(-24.5, -19.5, saturate((lx - 43.0) / 48.0)); // Carved stern castle crest
    float bowClean = 1.0;
    if (lx < -54.0 && lz > -36.5 && abs(ly) > 5.2) bowClean = 0.0;
    if (lx < -42.0 && lz > -37.0 && abs(ly) > 16.5) bowClean = 0.0;
    HullMask = (lz < cutZ && bowClean > 0.5) ? 1.0 : 0.0;

    // Dual-octave Retina-crisp triplanar Boston T_SaltOak wood grain + fine fiber micro-bump
    float3 absN = abs(WorldN);
    float3 w = pow(max(absN, 0.001), 4.0);
    w /= (w.x + w.y + w.z);
    float2 uvX = WorldPos.yz / 58.0;
    float2 uvY = WorldPos.xz / 58.0;
    float2 uvZ = WorldPos.xy / 58.0;
    float3 oak = Texture2DSample(OakTex, OakTexSampler, uvX).rgb * w.x +
                 Texture2DSample(OakTex, OakTexSampler, uvY).rgb * w.y +
                 Texture2DSample(OakTex, OakTexSampler, uvZ).rgb * w.z;
    float3 fine = Texture2DSample(OakTex, OakTexSampler, WorldPos.yz / 20.0).rgb * w.x +
                  Texture2DSample(OakTex, OakTexSampler, WorldPos.xz / 20.0).rgb * w.y +
                  Texture2DSample(OakTex, OakTexSampler, WorldPos.xy / 20.0).rgb * w.z;
    float eps = 0.0055;
    float oakL  = dot(oak, float3(0.3, 0.59, 0.11));
    float fineL = dot(fine, float3(0.3, 0.59, 0.11));
    float oakDX = dot(Texture2DSample(OakTex, OakTexSampler, uvX + float2(eps, 0)).rgb * w.x +
                      Texture2DSample(OakTex, OakTexSampler, uvY + float2(eps, 0)).rgb * w.y +
                      Texture2DSample(OakTex, OakTexSampler, uvZ + float2(eps, 0)).rgb * w.z, float3(0.3, 0.59, 0.11)) - oakL;
    float oakDY = dot(Texture2DSample(OakTex, OakTexSampler, uvX + float2(0, eps)).rgb * w.x +
                      Texture2DSample(OakTex, OakTexSampler, uvY + float2(0, eps)).rgb * w.y +
                      Texture2DSample(OakTex, OakTexSampler, uvZ + float2(0, eps)).rgb * w.z, float3(0.3, 0.59, 0.11)) - oakL;
    float woodGrain = lerp(0.76, 1.24, saturate(oakL * 1.9 + fineL * 0.75));
    // Rich warm weathered oak matching Long Wharf Timber_Deck & the Title Screen galleon (never black, never pale grey!)
    float3 outCol = BaseCol * float3(1.12, 0.98, 0.84) * lerp(1.0, woodGrain, 0.74);
    DetailNormal = normalize(float3(BaseNorm.xy + float2(-oakDX, -oakDY) * 6.8, max(0.22, BaseNorm.z)));
    DetailRough = saturate(0.76 + (0.42 - oakL) * 0.25);
    // Warm timber ambient bounce matching Timber.hlsl so shadowed hull carvings stay rich & crisp at Dusk/Night!
    HullBounce = outCol * (AmbientTint.rgb * 1.25 + float3(0.026, 0.020, 0.014));
    return outCol;
    '''
    hargs=dict(BaseCol=(s_base,''),BaseNorm=(s_norm,''),BaseRough=(s_orm,'G'),LocalPos=(lpos,''),
               WorldPos=(wpos,''),WorldN=(n('VertexNormalWS',-1050,500),''),
               OakTex=(n('TextureObject',-1050,620,texture=tex_oak),''),AmbientTint=(hull_amb,''))
    sh_h=n('Custom',-520,-40,code=hull_code,description='BerthMeshyHull',output_type=vec,
           inputs=[props(u.CustomInput(),input_name=k) for k in hargs],
           additional_outputs=[props(u.CustomOutput(),output_name='DetailNormal',output_type=vec),
                               props(u.CustomOutput(),output_name='DetailRough',output_type=one),
                               props(u.CustomOutput(),output_name='HullMask',output_type=one),
                               props(u.CustomOutput(),output_name='HullBounce',output_type=vec)])
    for k,(src,pin) in hargs.items(): assert M.connect_material_expressions(src,pin,sh_h,k),k
    assert M.connect_material_property(sh_h,'',u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(sh_h,'DetailRough',u.MaterialProperty.MP_ROUGHNESS)
    assert M.connect_material_property(n('Constant',-320,140,r=0.14),'',u.MaterialProperty.MP_SPECULAR)
    assert M.connect_material_property(n('Constant',-320,220,r=0.04),'',u.MaterialProperty.MP_METALLIC)
    assert M.connect_material_property(sh_h,'DetailNormal',u.MaterialProperty.MP_NORMAL)
    assert M.connect_material_property(sh_h,'HullMask',u.MaterialProperty.MP_OPACITY_MASK)
    assert M.connect_material_property(sh_h,'HullBounce',u.MaterialProperty.MP_EMISSIVE_COLOR)
    _mooring_wpo(m_hull,n)
    assert E.save_loaded_asset(m_hull,False)

    # 2. Masts, Yards & 3D Oak Helm Wheel + subtle AmbientTint sky-bounce + Mooring WPO
    m_wood,n=make_mat('M_BerthRigWood')
    wood_code='''
    float2 uv = UV * float2(1.4, 0.55);
    float3 oak = Texture2DSample(OakTex, OakTexSampler, uv).rgb;
    float eps = 0.005;
    float l0 = dot(oak, float3(0.3, 0.59, 0.11));
    float dx = dot(Texture2DSample(OakTex, OakTexSampler, uv + float2(eps, 0)).rgb, float3(0.3, 0.59, 0.11)) - l0;
    float dy = dot(Texture2DSample(OakTex, OakTexSampler, uv + float2(0, eps)).rgb, float3(0.3, 0.59, 0.11)) - l0;
    float3 col = oak * float3(0.68, 0.56, 0.44);
    OutNorm = normalize(float3(-dx * 6.5, -dy * 6.5, 1.0));
    OutRough = saturate(0.72 + (0.4 - l0) * 0.30);
    OutBounce = col * (AmbientTint.rgb * 1.35 + float3(0.022, 0.017, 0.012));
    return col;
    '''
    wargs=dict(UV=n('TextureCoordinate',-860,-80,coordinate_index=0),
               OakTex=n('TextureObject',-860,80,texture=tex_oak),
               AmbientTint=n('CollectionParameter',-860,240,collection=sky_mpc,parameter_name='AmbientTint'))
    sh_w=n('Custom',-460,0,code=wood_code,description='BerthRigOak',output_type=vec,
           inputs=[props(u.CustomInput(),input_name=k) for k in wargs],
           additional_outputs=[props(u.CustomOutput(),output_name='OutNorm',output_type=vec),
                               props(u.CustomOutput(),output_name='OutRough',output_type=one),
                               props(u.CustomOutput(),output_name='OutBounce',output_type=vec)])
    for k,v in wargs.items(): assert M.connect_material_expressions(v,'',sh_w,k),k
    assert M.connect_material_property(sh_w,'',u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(sh_w,'OutNorm',u.MaterialProperty.MP_NORMAL)
    assert M.connect_material_property(sh_w,'OutRough',u.MaterialProperty.MP_ROUGHNESS)
    assert M.connect_material_property(sh_w,'OutBounce',u.MaterialProperty.MP_EMISSIVE_COLOR)
    _mooring_wpo(m_wood,n)
    assert E.save_loaded_asset(m_wood,False)

    # 3. Twisted Tarred Hemp Rigging + AmbientTint sky-bounce + Mooring WPO
    m_rope,n=make_mat('M_BerthRigRope')
    rope_code='''
    float twist = sin((UV.x * 3.0 + UV.y * 4.5) * 6.28318);
    float fiber = sin(UV.y * 38.0 + twist * 1.4) * 0.5 + 0.5;
    float3 baseCol = lerp(float3(0.24, 0.19, 0.14), float3(0.46, 0.37, 0.27), 0.5 + 0.35 * twist + 0.15 * fiber);
    RopeNorm = normalize(float3(cos((UV.x * 3.0 + UV.y * 4.5) * 6.28318) * 0.55, 0.25 * twist, 1.0));
    RopeBounce = baseCol * (AmbientTint.rgb * 1.40 + float3(0.020, 0.016, 0.011));
    return baseCol;
    '''
    rargs=dict(UV=n('TextureCoordinate',-760,-60,coordinate_index=0),
               AmbientTint=n('CollectionParameter',-760,120,collection=sky_mpc,parameter_name='AmbientTint'))
    sh_r=n('Custom',-420,0,code=rope_code,description='BerthTwistedHemp',output_type=vec,
           inputs=[props(u.CustomInput(),input_name=k) for k in rargs],
           additional_outputs=[props(u.CustomOutput(),output_name='RopeNorm',output_type=vec),
                               props(u.CustomOutput(),output_name='RopeBounce',output_type=vec)])
    for k,v in rargs.items(): assert M.connect_material_expressions(v,'',sh_r,k),k
    assert M.connect_material_property(sh_r,'',u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(sh_r,'RopeNorm',u.MaterialProperty.MP_NORMAL)
    assert M.connect_material_property(sh_r,'RopeBounce',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert M.connect_material_property(n('Constant',-320,220,r=0.86),'',u.MaterialProperty.MP_ROUGHNESS)
    _mooring_wpo(m_rope,n)
    assert E.save_loaded_asset(m_rope,False)

    # 4. Furled Aged Linen Harbor Sails & Crimson Pennants + AmbientTint sky-bounce + Mooring WPO
    m_sail,n=make_mat('M_BerthRigSail',two_sided=True,subsurface=True)
    tex_sc=E.load_asset(root+'/T_TitleSail_Color')
    tex_sn=E.load_asset(root+'/T_TitleSail_Normal')
    assert tex_sc and tex_sn,'Run title_screen first to import T_TitleSail textures'
    uv0=n('TextureCoordinate',-1140,-140,coordinate_index=0)
    aux=n('TextureCoordinate',-1140,120,coordinate_index=1)
    smp_c=n('TextureSample',-840,-240,texture=tex_sc,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    smp_n=n('TextureSample',-840,-40,texture=tex_sn,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    assert M.connect_material_expressions(uv0,'',smp_c,'UVs')
    assert M.connect_material_expressions(uv0,'',smp_n,'UVs')
    sail_code='''
    float isFlag = step(0.5, Aux.x);
    float sailTone = 0.90 + 0.12 * frac(Aux.y * 3.7);
    float3 canvas = TexCol * float3(0.95, 0.90, 0.82) * sailTone;
    float weaveVal = dot(TexCol, float3(0.33, 0.34, 0.33));
    float3 crimson = float3(0.42, 0.075, 0.062) * (0.76 + 0.34 * weaveVal);
    float3 col = lerp(canvas, crimson, isFlag);
    SailNorm = normalize(float3(TexNorm.xy * lerp(1.25, 0.50, isFlag), max(0.22, TexNorm.z)));
    SailRough = lerp(0.94, 0.86, isFlag);
    SailSpec = 0.06;
    SailSubsurface = col * float3(0.48, 0.54, 0.64);
    SailOpacity = 0.66;
    SailBounce = col * AmbientTint.rgb * 1.55;
    return col;
    '''
    sargs=dict(UV=uv0,Aux=aux,TexCol=smp_c,TexNorm=smp_n,
               AmbientTint=n('CollectionParameter',-840,220,collection=sky_mpc,parameter_name='AmbientTint'))
    sh_s=n('Custom',-480,-80,code=sail_code,description='BerthFurledSailCloth',output_type=vec,
           inputs=[props(u.CustomInput(),input_name=k) for k in sargs],
           additional_outputs=[props(u.CustomOutput(),output_name='SailNorm',output_type=vec),
                               props(u.CustomOutput(),output_name='SailRough',output_type=one),
                               props(u.CustomOutput(),output_name='SailSpec',output_type=one),
                               props(u.CustomOutput(),output_name='SailSubsurface',output_type=vec),
                               props(u.CustomOutput(),output_name='SailOpacity',output_type=one),
                               props(u.CustomOutput(),output_name='SailBounce',output_type=vec)])
    for k,v in sargs.items(): assert M.connect_material_expressions(v,'',sh_s,k),k
    assert M.connect_material_property(sh_s,'',u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(sh_s,'SailNorm',u.MaterialProperty.MP_NORMAL)
    assert M.connect_material_property(sh_s,'SailRough',u.MaterialProperty.MP_ROUGHNESS)
    assert M.connect_material_property(sh_s,'SailSpec',u.MaterialProperty.MP_SPECULAR)
    assert M.connect_material_property(sh_s,'SailSubsurface',u.MaterialProperty.MP_SUBSURFACE_COLOR)
    assert M.connect_material_property(sh_s,'SailOpacity',u.MaterialProperty.MP_OPACITY)
    assert M.connect_material_property(sh_s,'SailBounce',u.MaterialProperty.MP_EMISSIVE_COLOR)
    _mooring_wpo(m_sail,n,with_pennant=True,aux_node=aux,uv_node=uv0)
    assert E.save_loaded_asset(m_sail,False)
    return m_hull,m_wood,m_rope,m_sail

def brow():
    m=shipyard.Vessel(1765)
    # Land directly onto the real oak waist deck floor of the moored Meshy galleon (Z = +104 cm)!
    end=ship_world(12.0,-22.0,-54.2)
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
    # Tie stern and bow mooring hawsers directly to the moored Meshy galleon's port rails!
    for y,to in [(-2080,ship_world(54.0,-19.0,-29.0)),(-360,ship_world(-36.0,-16.5,-37.5))]:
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

    # Mount the EXACT same high-resolution hybrid 3D galleon from the Title Screen (with neatly furled harbor sails!)
    ship_mesh=E.load_asset(SHIP_MESH_PATH)
    sky_mpc=E.load_asset(root+'/MPC_BostonSky')
    assert ship_mesh and sky_mpc,'Meshy ship mesh or MPC_BostonSky missing'
    m_hull,m_wood,m_rope,m_sail=_build_berth_materials(sky_mpc)
    rig_wood,rig_rope,rig_sail=title_rigging.build_rigging_meshes(furled=True,prefix='SM_BerthRig')

    for name,mesh,mat,shdw in [
        ('Merchant',ship_mesh,m_hull,True),
        ('MerchantWood',rig_wood,m_wood,True),
        ('MerchantRope',rig_rope,m_rope,False),
        ('MerchantSails',rig_sail,m_sail,True),
    ]:
        c=place(name,mesh,mat,(BERTH_X,BERTH_Y,BERTH_BASE_Z),(BERTH_SCALE,)*3,lit=shdw)
        c.get_owner().set_actor_rotation(u.Rotator(0,0,BERTH_YAW_DEG),False)
        # Match Long Wharf Timber_Deck & Chapter_Brow channel 0 so the hull isn't double-lit by town street lights!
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
    for tag,loc in [('PierFreight',(45,-1010,1)),('DeckFreight',(708,-1389,102))]:
        if tag=='PierFreight':
            for uv in parcel.info: uv.y=0.
            c=place(tag,parcel.build('SM_ChapterPierParcel'),E.load_asset(root+'/M_ChapterBrow'),loc)
        else:
            c=place(tag,mesh,E.load_asset(root+'/M_MooredVessel'),loc)
        props(c.get_owner(),tags=[tag])
        props(c,lighting_channels=u.LightingChannels(True,False,False))
        link(c)
    # Persist exact measured Meshy deck floor foot positions (safely inboard on quarterdeck, waist, forecastle, bow)!
    for i,(lx,ly,lz) in enumerate([(50.0,-7.5,-32.2),(25.0,-11.0,-54.5),(-12.0,-11.0,-41.7),(-26.0,-10.5,-40.0)]):
        foot=actors.spawn_actor_from_class(u.TargetPoint,u.Vector(*ship_world(lx,ly,lz)))
        foot.set_actor_label('Chapter_Sailor'+str(i))
        props(foot,tags=['Deckhand'+str(i)])
