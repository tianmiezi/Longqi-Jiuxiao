select=set(os.getenv('LQ_GRAPH','').split(','))
def choose(name):return not os.getenv('LQ_GRAPH') or name in select
if choose('terrain'):
 make('M_Route')
 target(custom('Transfer island silhouette at altitude',read12('Horizon23'),dict(Data=coords(),P=pos(),Eye=eye(),Ready=vec('NearSurface'),Skirt=(colour(),'A')),3,710),'','WORLD_POSITION_OFFSET')
 main_rgb('Valley',dict(Herd27=vec('Herd27'),Bent=tex('CoralLight'),Facies=geology('Diorite'),Slate=geology('Schist'),Firn=geology('FirnThreads'),Marl=geology('Marl'),P=pos(),Eye=eye(),Base=colour(),Shade=(colour(),'A'),Data=coords(),Zone=vec('Atmosphere'),T=clock(),
    CloudMask=tex('Mantle'),Budget=vec('Budget22'),Hearth=tex('Hearth17'),Country=tex('Ranges23'),Core=tex('Waterside23'),Tuft=tex('Tufts'),Ridge=tex('Granite23'),RimTex=tex('Rim27'),Shingle=tex('Shingle27'),Sand=tex('Drift23'),Flow=tex('Tide'),Seed=tex('Blossom')))
 done()
if choose('rock'):
 make('M_Buttress')
 main_rgb('Cliff',dict(Slate=geology('Schist'),Firn=geology('FirnThreads'),P=pos(),Eye=eye(),Base=colour(),Data=coords(),Zone=vec('Atmosphere'),Rock=tex('Granite23')))
 done()
 make('M_LookingGlass')
 main_rgb('Mirror',dict(P=pos(),Eye=eye(),Base=colour(),Flow=tex('Tide'),T=clock()))
 done()
if choose('leaves'):
 make('M_Grove',u.BlendMode.BLEND_MASKED)
 m.set_editor_property('opacity_mask_clip_value',.287)
 p=pos();uv=coords();v=colour()
 dual('Canopy',dict(Tint=v,Region=vec('Region'),Passage=tex('Passage'),Atlas=tex('Arbour17'),Stand=tex('Stand23'),Country=tex('Ranges23'),Shoot=tex('Bough17'),Bark=tex('Periderm17'),P=p,Eye=eye(),Data=uv,Zone=vec('Atmosphere')),'OPACITY_MASK')
 target(custom('Leaves in a common wind',read12('Leaves'),dict(T=clock(),P=p,Eye=eye(),Data=uv),3,680),'','WORLD_POSITION_OFFSET')
 done()
if choose('water'):
 for name in ['M_Reach','M_Shallow']:
  make(name,u.BlendMode.BLEND_TRANSLUCENT)
  p=pos();t=clock();v=colour();cam=eye()
  jet=custom('long shallow water or swell',read12('Swell'),dict(P=p,Eye=cam,T=t,Data=v,Region=vec('Region')),3,745)
  target(jet,'','WORLD_POSITION_OFFSET')
  dual('Ocean22' if name=='M_Reach' else 'Lake',dict(PoolMap=tex('SpaceShelf'),Budget=vec('Budget22'),P=p,Eye=cam,T=t,Data=v,Zone=vec('Surface'),Region=vec('Region'),WindSea=tex('WindSea'),Combers=tex('Combers'),RimTex=tex('Rim27'),Mantle=tex('Mantle'),Littoral=tex('Littoral'),Coastline=tex('SeaSounding'),Country=tex('Ranges23'),Orogen=tex('Orogen'),Wave=tex('Tide'),Cloud=tex('Daylight'),Coast=tex('Tufts'),Passage=tex('Passage'),Sun=vec('Sun'),Keel=vec('Keel'),Course=vec('Course')))
  done()
if choose('inland'):
 make('M_Inland21',u.BlendMode.BLEND_TRANSLUCENT)
 p=pos();t=clock();v=colour();cam=eye()
 jet=custom('Capillary and gravity wave crests',read12('Swell'),dict(P=p,Eye=cam,T=t,Data=v,Region=vec('Region')),3,745)
 target(jet,'','WORLD_POSITION_OFFSET')
 dual('Inland21',dict(P=p,Eye=cam,T=t,Data=v,Zone=vec('Surface'),Mantle=tex('Mantle'),Wave=tex('Tide'),Coastline=tex('SeaSounding'),Sounding=tex('Sounding21'),Sun=vec('Sun'),Keel=vec('Keel'),Course=vec('Course')))
 done()
if choose('sky'):
 make('M_Vault')
 main_rgb('Day',dict(Basin=vec('Basin32'),Optics=tex('Vault25'),Mantle=tex('Mantle'),FrameKm=vec('FrameKm'),HomeX=vec('HomeX'),HomeY=vec('HomeY'),HomeZ=vec('HomeZ'),P=pos(),Eye=eye(),Zone=vec('Atmosphere'),Region=vec('Region'),Light=vec('Exposure'),PoleDir=var('Pole',(.284,-.472,.834)),Solar=var('Sun',(.34,.706,.628)),MoonDir=var('Moon',(.496,-.71,.482)),Lunar=tex('Lunar27'),LunaEast=vec('LunaEast'),LunaUp=vec('LunaUp'),T=clock(),Night=tex('Infinity'),Chord=tex('Transmission22'),Incident=tex('Incident22'),Cloud=tex('Daylight'),Weather=tex('Weather')))
 done()
if choose('sky') or choose('volume'):
 make('M_CloudSail',u.BlendMode.BLEND_TRANSLUCENT)
 dual('Clouds',dict(Basin=vec('Basin32'),SceneCm=node('SceneDepth',-1460,812),ShellCm=node('PixelDepth',-1460,992),Budget=vec('Budget22'),FrameKm=vec('FrameKm'),Tuft=tex('Daylight'),Erosion=tex('Froth25'),Column=tex('Vapour25'),Edge=tex('WeatherEdge25'),P=pos(),Eye=eye(),T=clock(),Sun=vec('Sun'),Deck=vec('Deck'),Bridge=vec('Bridge'),Zone=vec('Atmosphere')))
 done()
if choose('court32'):
 for motion32 in (False,True):
  make('M_Swim32' if motion32 else 'M_Court32')
  p=pos();t=clock();uv=coords();uv1=node('TextureCoordinate',-1450,670,coordinate_index=1)
  if motion32:target(custom('Court fauna',read12('Swim32'),dict(Pt=p,Tick=t,Kind=uv,Cell=uv1,Diver=vec('Diver32')),3,750),'','WORLD_POSITION_OFFSET')
  base=colour()
  main_rgb('Court32',dict(P=p,Eye=eye(),Kind=uv,Cell=uv1,Base=base,SunVis=(base,'A'),T=t,Basin=vec('Basin32'),Wave=tex('Tide'),Stone=tex('Granite23')))
  done()
if choose('dragon'):
 make('M_Pearl')
 main_rgb('Jade',dict(P=pos(),Eye=eye(),Base=colour(),Zone=vec('Atmosphere'),Sun=vec('Sun'),Data=coords(),N=node('PixelNormalWS',-1440,322),Patina=tex('Weather'),Wear=tex('Crags'),Scute=tex('Scute19')))
 done()
if choose('reef'):
 make('M_Nursery')
 p=pos();t=clock();uv=coords();v=colour()
 target(custom('Eelgrass and swimming',read12('Swimmers'),dict(P=p,Eye=eye(),Observer=vec('Observer'),T=t,Data=uv,Region=vec('Region'),LocalFish=node('TextureCoordinate',-1450,670,coordinate_index=1)),3,735),'','WORLD_POSITION_OFFSET')
 main_rgb('Reef',dict(BodyBand=(v,'A'),Pigment=tex('Livery26'),Bent=tex('CoralLight'),Sinter=geology('SinterGrit'),Marl=geology('Marl'),P=p,Eye=eye(),Base=v,Data=uv,Zone=vec('Atmosphere'),Region=vec('Region'),T=t,W=tex('Tide'),F=tex('Granite23')))
 done()
if choose('orb'):
 make('M_Planet',u.BlendMode.BLEND_TRANSLUCENT)
 dual('Earth',dict(AirTime=vec('AirTime'),Optics=tex('Vault25'),FrameKm=vec('FrameKm'),P=pos(),Eye=eye(),Zone=vec('Atmosphere'),Solar=vec('Sun'),T=clock(),Light=vec('Exposure'),MoonDir=vec('Moon'),PoleDir=vec('Pole'),Bridge=vec('Bridge'),HomeX=vec('HomeX'),HomeY=vec('HomeY'),HomeZ=vec('HomeZ'),Synoptic=tex('Cyclone'),Globe=tex('Biosphere17'),Weather=tex('Monsoon'),Cloud=tex('Daylight'),Chord=tex('Transmission22'),Incident=tex('Incident22'),Mantle=tex('Mantle'),Littoral=tex('Littoral'),Orogen=tex('Ranges23')))
 done()
 make('M_DistantStars',u.BlendMode.BLEND_ADDITIVE)
 dual('Stars',dict(P=pos(),Eye=eye(),Sun=vec('Sun'),MoonDir=vec('Moon'),FrameKm=vec('FrameKm'),Tint=colour(),Light=vec('Exposure'),UV=coords()))
 done()
if choose('wild27'):
 make('M_Wild27')
 sk=coords();part=node('TextureCoordinate',-1400,340,coordinate_index=1)
 bend=custom('Pod and grazing motion',read12('Swim27'),dict(Skin=sk,Joint=part,T=clock(),Proximity=vec('Proximity')),3,588)
 td=node('Transform',-180,491,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
 assert L.connect_material_expressions(bend,'',td,'')
 target(td,'','WORLD_POSITION_OFFSET')
 main_rgb('Fauna27',dict(P=pos(),Eye=eye(),Base=colour(),Skin=sk,Joint=part,Zone=vec('Atmosphere'),N=node('PixelNormalWS',-1280,130),Patina=tex('Pelt28')))
 done()
if choose('basin'):
 make('M_Shore22')
 p=pos();uv=coords()
 target(custom('Shoreline wind',read12('ShoreWind22'),dict(P=p,T=clock(),Data=uv),3,694),'','WORLD_POSITION_OFFSET')
 main_rgb('Shore22',dict(P=p,Eye=eye(),Base=colour(),Data=uv,Zone=vec('Atmosphere')))
 done()
 make('M_Cascade22',u.BlendMode.BLEND_TRANSLUCENT)
 dual('Cascade22',dict(P=pos(),Eye=eye(),Base=colour(),Data=coords(),T=clock(),Noise=tex('Daylight'),Wave=tex('Tide'),Zone=vec('Atmosphere')))
 done()
if choose('moon33') or choose('lunarsoil'):
 # The far cap and the ground share clockwise outward triangles. A mobile
 # depth buffer can round both sides of the cap to the same value.
 make('M_Mare33',cull=True)
 v=colour()
 main_rgb('Mare33',dict(Pt=pos(),Eye=eye(),Flags=coords(),Co=v,Visibility=(v,'A'),Normal33=node('PixelNormalWS',-1420,300),KeyLight=var('KeyLight',(-.3766,-.8075,.454)),Dust=tex('Dust33'),Bowl=tex('Impact33'),Centre35=var('Centre35',(17200.,14200.,0.)),East35=var('East35',(1.,0.,0.)),North35=var('North35',(0.,1.,0.))))
 done()
if choose('moonsky33') or choose('moon33'):
 make('M_SkyMoon33')
 main_rgb('SkyMoon33',dict(Pt=pos(),Eye=eye(),Orbit=var('Orbit',(.181,.0,.084125)),KeyLight=var('KeyLight',(-.3766,-.8075,.454)),Bearing=var('Bearing',(.966,.144,.216)),Geoid=tex('Terra33'),Clouds=tex('Weather33')))
 done()
u.log("XR_ASSETS_DONE")
