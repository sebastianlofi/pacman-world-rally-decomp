# Pac-Man World Rally (PC) -- nmake makefile for Microsoft Visual C++ .NET 2003 (cl 13.10.3077).
#
#   nmake            compile every unit into $(OUT) and archive the objects into $(OUT)\PMR.lib
#   nmake clean      remove $(OUT)
#
# Run from a Visual Studio .NET 2003 command prompt (vcvars32.bat), so that cl, lib, INCLUDE and
# LIB point at the VC7 toolchain.

CC       = cl
LIBEXE   = lib
OUT      = build

INCLUDES = /Iinclude /Isrc
# Default flags: speed optimisation, Pentium 4 tuning, C++ exception handling, static CRT,
# no string pooling.
CFLAGS   = /nologo /c /O2 /G7 /GX /W3 /MT /GF-
# pooled string literals.
CFLAGS_GF = /nologo /c /O2 /G7 /GX /W3 /MT
# pooled string literals; stack buffer security checks.
CFLAGS_GF_GS = /nologo /c /O2 /G7 /GX /W3 /MT /GS
# pooled string literals; stack buffer security checks; only explicitly inline functions inlined.
CFLAGS_GF_GS_OB1 = /nologo /c /O2 /G7 /GX /W3 /MT /GS /Ob1
# stack buffer security checks.
CFLAGS_GS = /nologo /c /O2 /G7 /GX /W3 /MT /GF- /GS
# stack buffer security checks; only explicitly inline functions inlined.
CFLAGS_GS_OB1 = /nologo /c /O2 /G7 /GX /W3 /MT /GF- /GS /Ob1
# no C++ exception handling.
CFLAGS_NOEH = /nologo /c /O2 /G7 /W3 /MT /GF-
# full optimisation (/Ox: no function-level linking; the file's functions stay in source order).
CFLAGS_OX = /nologo /c /Ox /G7 /GX /W3 /MT /GF-
# full optimisation (/Ox: no function-level linking; the file's functions stay in source order); pooled string literals; stack buffer security checks.
CFLAGS_OX_GF_GS = /nologo /c /Ox /GF /G7 /GX /W3 /MT /GS
# full optimisation (/Ox: no function-level linking; the file's functions stay in source order); stack buffer security checks.
CFLAGS_OX_GS = /nologo /c /Ox /G7 /GX /W3 /MT /GF- /GS
# full optimisation (/Ox: no function-level linking; the file's functions stay in source order); only explicitly inline functions inlined.
CFLAGS_OX_OB1 = /nologo /c /Ox /G7 /GX /W3 /MT /GF- /Ob1
# per-file flags.
CFLAGS_SND = /nologo /c /O1 /Oi /Op /GX /GS /W3 /G7 /MT

OBJS = \
	$(OUT)\src\BSLibs\Audio\AudioLib.obj \
	$(OUT)\src\BSLibs\Audio\StreamingAudio.obj \
	$(OUT)\src\BSLibs\Audio\Win32\AudioLib_.obj \
	$(OUT)\src\BSLibs\Audio\Win32\StreamingAudio_.obj \
	$(OUT)\src\BSLibs\Core\BSPN0.obj \
	$(OUT)\src\BSLibs\Core\CmdLine.obj \
	$(OUT)\src\BSLibs\Core\INIParser.obj \
	$(OUT)\src\BSLibs\Core\Memory.obj \
	$(OUT)\src\BSLibs\Core\SBMath.obj \
	$(OUT)\src\BSLibs\Core\SbClasses.obj \
	$(OUT)\src\BSLibs\Core\TimeHandler.obj \
	$(OUT)\src\BSLibs\Core\UTF8.obj \
	$(OUT)\src\BSLibs\Core\Win32\SBMath_.obj \
	$(OUT)\src\BSLibs\Core\Win32\TimeHandler_.obj \
	$(OUT)\src\BSLibs\Core\strlcpy.obj \
	$(OUT)\src\BSLibs\Display\Animation.obj \
	$(OUT)\src\BSLibs\Display\Display.obj \
	$(OUT)\src\BSLibs\Display\DrawCmdManager.obj \
	$(OUT)\src\BSLibs\Display\FontManager.obj \
	$(OUT)\src\BSLibs\Display\GFX.obj \
	$(OUT)\src\BSLibs\Display\Image_DXTC.obj \
	$(OUT)\src\BSLibs\Display\Interface.obj \
	$(OUT)\src\BSLibs\Display\LightStateManager.obj \
	$(OUT)\src\BSLibs\Display\PC\Display_GL.obj \
	$(OUT)\src\BSLibs\Display\PC\Display_PC.obj \
	$(OUT)\src\BSLibs\Display\PC\GFX_PC.obj \
	$(OUT)\src\BSLibs\Display\PC\GFX_PSP.obj \
	$(OUT)\src\BSLibs\Display\PC\GLExtensions.obj \
	$(OUT)\src\BSLibs\Display\PC\Interface_PC.obj \
	$(OUT)\src\BSLibs\Display\PC\RenderStateManager_PC.obj \
	$(OUT)\src\BSLibs\Display\PC\ShaderManager_GL.obj \
	$(OUT)\src\BSLibs\Display\PC\ShaderManager_GL_EXT.obj \
	$(OUT)\src\BSLibs\Display\PC\ShaderManager_GL_NV.obj \
	$(OUT)\src\BSLibs\Display\PC\ShaderManager_PC.obj \
	$(OUT)\src\BSLibs\Display\PC\TextureManager_GL.obj \
	$(OUT)\src\BSLibs\Display\PC\TextureManager_PC.obj \
	$(OUT)\src\BSLibs\Display\PC\Viewport_GL.obj \
	$(OUT)\src\BSLibs\Display\PC\Viewport_PC.obj \
	$(OUT)\src\BSLibs\Display\RenderStateManager.obj \
	$(OUT)\src\BSLibs\Display\SceneManager.obj \
	$(OUT)\src\BSLibs\Display\ShaderManager.obj \
	$(OUT)\src\BSLibs\Display\Text.obj \
	$(OUT)\src\BSLibs\Display\TextureManager.obj \
	$(OUT)\src\BSLibs\Display\Viewport.obj \
	$(OUT)\src\BSLibs\Engine\CollisionLib\CollisionManager.obj \
	$(OUT)\src\BSLibs\Engine\Core\DataChunk.obj \
	$(OUT)\src\BSLibs\Engine\Core\DataGamePackLoad_Base.obj \
	$(OUT)\src\BSLibs\Engine\Core\DrivingFFModel.obj \
	$(OUT)\src\BSLibs\Engine\Core\ExtractKey.obj \
	$(OUT)\src\BSLibs\Engine\Core\ForceFeedbackModel.obj \
	$(OUT)\src\BSLibs\Engine\Core\GeometryHandler.obj \
	$(OUT)\src\BSLibs\Engine\Core\IType.obj \
	$(OUT)\src\BSLibs\Engine\Core\MatrixCache.obj \
	$(OUT)\src\BSLibs\Engine\Core\ProcessManager.obj \
	$(OUT)\src\BSLibs\Engine\Core\Random.obj \
	$(OUT)\src\BSLibs\Engine\Core\ShaderHolder.obj \
	$(OUT)\src\BSLibs\Engine\Core\SoundManager.obj \
	$(OUT)\src\BSLibs\Engine\Core\StateManager.obj \
	$(OUT)\src\BSLibs\Engine\Core\TIFF.obj \
	$(OUT)\src\BSLibs\Engine\Core\TimeService.obj \
	$(OUT)\src\BSLibs\Engine\Core\Win32\DataGamePackLoad_Base_.obj \
	$(OUT)\src\BSLibs\Engine\Core\Win32\StateManager_.obj \
	$(OUT)\src\BSLibs\Engine\Processes\BulletHoles_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Collisions_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Coronas_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\DynamicObjectManager_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\FileStreaming_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Flashes_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\ForceFeedback_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Input_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\InterfaceObject.obj \
	$(OUT)\src\BSLibs\Engine\Processes\LensFlare_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Lights_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Lines_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\NavPoints_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\NetInstance.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Particles_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Players_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\SoundManager_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\SphereTree_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\SurfaceParticles_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\TextConsole_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\ThingLights_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\ThingList.obj \
	$(OUT)\src\BSLibs\Engine\Processes\ThingManager_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\ThingSource_Base.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Thing_Base.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Tiles_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\TimeHandler_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Trails_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\VertexColorSequence_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\ViewManager_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Volumes_Process.obj \
	$(OUT)\src\BSLibs\Engine\Processes\Win32\GameSettings_Process_.obj \
	$(OUT)\src\BSLibs\Engine\Things\ThingSource_Critter.obj \
	$(OUT)\src\BSLibs\Engine\Things\ThingSource_Item.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Attach.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Critter.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Debris.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Destructible.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Destructible_Movable.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Destructible_PhysicalObject.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Emitter.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_EventSequence.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Item.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Lightning.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Looker.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Projectile.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_RadarBlip.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_SoundSequence.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_Tracer.obj \
	$(OUT)\src\BSLibs\Engine\Things\Thing_WildCard.obj \
	$(OUT)\src\BSLibs\Engine\Utilities\OBoxHolder.obj \
	$(OUT)\src\BSLibs\Engine\Utilities\OConvexHullHolder.obj \
	$(OUT)\src\BSLibs\IO\InputDevice.obj \
	$(OUT)\src\BSLibs\IO\InputManager.obj \
	$(OUT)\src\BSLibs\IO\InputSet.obj \
	$(OUT)\src\PMR\AI_Battle.obj \
	$(OUT)\src\PMR\AI_Race.obj \
	$(OUT)\src\PMR\ActionManager_Process_Game.obj \
	$(OUT)\src\PMR\ButtonMap.obj \
	$(OUT)\src\PMR\Game.obj \
	$(OUT)\src\PMR\GameSettings_Process_Game.obj \
	$(OUT)\src\PMR\GhostKartData.obj \
	$(OUT)\src\PMR\InterfaceManager_Process_Game.obj \
	$(OUT)\src\PMR\Main.obj \
	$(OUT)\src\PMR\Network_Process_Game.obj \
	$(OUT)\src\PMR\Player_PMR_TrackLogic.obj \
	$(OUT)\src\PMR\Players_Process_PMR.obj \
	$(OUT)\src\PMR\State_Game.obj \
	$(OUT)\src\PMR\State_GameManager.obj \
	$(OUT)\src\PMR\State_Movie.obj \
	$(OUT)\src\PMR\State_Shutdown.obj \
	$(OUT)\src\PMR\State_TitleScreen.obj \
	$(OUT)\src\PMR\Thing_PMR_Kart_Base.obj \
	$(OUT)\src\PMR\Triggers_Process_Game.obj \
	$(OUT)\src\PMR\Win32\GameSettings_Process_Game_.obj \
	$(OUT)\src\PMR\agents\b2_00414000.obj \
	$(OUT)\src\PMR\agents\b2_00430000.obj \
	$(OUT)\src\PMR\agents\b2_PMRKartCamera.obj \
	$(OUT)\src\PMR\agents\b2_Thing_PMR_Critter.obj \
	$(OUT)\src\PMR\agents\b2_Thing_PMR_Kart.obj \
	$(OUT)\src\PMR\agents\b2_Thing_PMR_Kart_Manager.obj \
	$(OUT)\src\PMR\agents\b3_ActionManager.obj \
	$(OUT)\src\PMR\agents\b3_Collisions.obj \
	$(OUT)\src\PMR\agents\b3_GameSettings.obj \
	$(OUT)\src\PMR\agents\b3_Misc.obj \
	$(OUT)\src\PMR\agents\b3_Motion.obj \
	$(OUT)\src\PMR\agents\b3_Net.obj \
	$(OUT)\src\PMR\agents\b4_CameraStack.obj \
	$(OUT)\src\PMR\agents\b4_InterfaceManager_Process.obj \
	$(OUT)\src\PMR\agents\b4_Network_Process.obj \
	$(OUT)\src\PMR\agents\b4_Triggers_Process.obj \
	$(OUT)\src\PMR\agents\b4_World_Process.obj \
	$(OUT)\src\PMR\agents\b6_input.obj \
	$(OUT)\src\PMR\agents\b6_process.obj \
	$(OUT)\src\PMR\agents\b7_things.obj \
	$(OUT)\src\PMR\agents\b9_interval.obj \
	$(OUT)\src\PMR\agents\b9_misc.obj \
	$(OUT)\src\PMR\agents\m2_0040ACC0.obj \
	$(OUT)\src\PMR\agents\m5_004243F0.obj \
	$(OUT)\src\PMR\agents\r10_drawrect.obj \
	$(OUT)\src\PMR\agents\r10_gs.obj \
	$(OUT)\src\PMR\agents\r10_setvar.obj \
	$(OUT)\src\PMR\agents\r11_gs.obj \
	$(OUT)\src\PMR\agents\r1_0041EBA0.obj \
	$(OUT)\src\PMR\agents\r1_00422E90.obj \
	$(OUT)\src\PMR\agents\r1_004230B0.obj \
	$(OUT)\src\PMR\agents\r2_42A910.obj \
	$(OUT)\src\PMR\agents\r2_42DC10.obj \
	$(OUT)\src\PMR\agents\r2_430290.obj \
	$(OUT)\src\PMR\agents\r2_4365B0.obj \
	$(OUT)\src\PMR\agents\r2_437B20.obj \
	$(OUT)\src\PMR\agents\r2_439100.obj \
	$(OUT)\src\PMR\agents\r3_0043D920.obj \
	$(OUT)\src\PMR\agents\r3_004450A0.obj \
	$(OUT)\src\PMR\agents\r3_00449100.obj \
	$(OUT)\src\PMR\agents\r3_00449670.obj \
	$(OUT)\src\PMR\agents\r3_004550E0.obj \
	$(OUT)\src\PMR\agents\r3_script.obj \
	$(OUT)\src\PMR\agents\r5_action.obj \
	$(OUT)\src\PMR\agents\r6_bodyiter.obj \
	$(OUT)\src\PMR\agents\r6_boxsweep.obj \
	$(OUT)\src\PMR\agents\r7_00496920.obj \
	$(OUT)\src\PMR\agents\r7_0049A7F0.obj \
	$(OUT)\src\PMR\agents\r7_004A8B10.obj \
	$(OUT)\src\PMR\agents\r7_004AB040.obj \
	$(OUT)\src\PMR\agents\r7_004AC9C0.obj \
	$(OUT)\src\PMR\agents\r9_4299D0.obj \
	$(OUT)\src\PMR\agents\r9_42A4D0.obj \
	$(OUT)\src\PMR\agents\r9_432A30.obj \
	$(OUT)\src\PMR\agents\r9_433C70.obj \
	$(OUT)\src\PMR\agents\r9_437950.obj \
	$(OUT)\src\PMR\agents\w1_004246F0.obj \
	$(OUT)\src\PMR\agents\w1_004251F0.obj \
	$(OUT)\src\PMR\agents\w1_0042C8B0.obj \
	$(OUT)\src\PMR\agents\w1_NetTypeLib.obj \
	$(OUT)\src\PMR\agents\w1_gs.obj \
	$(OUT)\src\PMR\agents\w2_0044AD70.obj \
	$(OUT)\src\PMR\agents\w2_00461AA0.obj \
	$(OUT)\src\PMR\agents\w2_NetStateManager_gs.obj \
	$(OUT)\src\PMR\agents\w2_Thing_PMR_Kart.obj \
	$(OUT)\src\PMR\agents\w2_net_interfaces.obj \
	$(OUT)\src\PMR\agents\w3_0049DFF0.obj \
	$(OUT)\src\PMR\agents\w3_gs.obj \
	$(OUT)\src\PMR\agents\w5_InputManager.obj \
	$(OUT)\src\PMR\agents\w5_ThingSource_Projectile.obj \
	$(OUT)\src\PMR\agents\w5_WndProc.obj \
	$(OUT)\src\PMR\big12\Kart_CheckTeleport.obj \
	$(OUT)\src\PMR\big12\Kart_SetAnimState.obj \
	$(OUT)\src\PMR\big12\Kart_SetModel.obj \
	$(OUT)\src\PMR\big12\Kart_SuspStep.obj \
	$(OUT)\src\PMR\big12\Kart_Update.obj \
	$(OUT)\src\PMR\big12\Kart_UpdateMain.obj \
	$(OUT)\src\PMR\big12\Particles_Advance.obj \
	$(OUT)\src\PMR\big12\Particles_EmitAnimated.obj \
	$(OUT)\src\PMR\big12\Rope_Step.obj \
	$(OUT)\src\PMR\big12\ScriptMgr_EvalPart.obj \
	$(OUT)\src\PMR\big12\Settings.obj \
	$(OUT)\src\PMR\big12\Thing_Step.obj \
	$(OUT)\src\PMR\big12\Thing_SweepThing.obj \
	$(OUT)\src\PMR\big12\Triggers_Tick.obj \
	$(OUT)\src\PMR\big12\gs_big12.obj \
	$(OUT)\src\PMR\big34\box_segment_004A92B0.obj \
	$(OUT)\src\PMR\big34\box_sweep_004A9F80.obj \
	$(OUT)\src\PMR\big34\bsp_trace_004A7870.obj \
	$(OUT)\src\PMR\big34\bump_base_004958F0.obj \
	$(OUT)\src\PMR\big34\critter_init_00499C90.obj \
	$(OUT)\src\PMR\big34\critter_turn_00493860.obj \
	$(OUT)\src\PMR\big34\gs_big34.obj \
	$(OUT)\src\PMR\big34\sound_voice_0049EC00.obj \
	$(OUT)\src\PMR\ghidra_tails.obj \
	$(OUT)\src\PMR\range1\fixed_array.obj \
	$(OUT)\src\PMR\range1\gs_range1.obj \
	$(OUT)\src\PMR\range1\unit_00401000.obj \
	$(OUT)\src\PMR\range1\unit_00410000.obj \
	$(OUT)\src\PMR\range1\unit_00420000.obj \
	$(OUT)\src\PMR\range1\unit_00430000.obj \
	$(OUT)\src\PMR\range2\fixed_array_r2.obj \
	$(OUT)\src\PMR\range2\gs_range2.obj \
	$(OUT)\src\PMR\range2\unit_00440000.obj \
	$(OUT)\src\PMR\range2\unit_00450000.obj \
	$(OUT)\src\PMR\range2\unit_00460000.obj \
	$(OUT)\src\PMR\range2b\gs_range2b.obj \
	$(OUT)\src\PMR\range2b\script_00454370.obj \
	$(OUT)\src\PMR\range2b\triggers_004526C0.obj \
	$(OUT)\src\PMR\range2b\unit_00450000b.obj \
	$(OUT)\src\PMR\range3\gs_0046B000.obj \
	$(OUT)\src\PMR\range3\unit_0046A000.obj \
	$(OUT)\src\PMR\range3\unit_0046B3D0.obj \
	$(OUT)\src\PMR\range3\unit_00470000.obj \
	$(OUT)\src\PMR\range3\unit_00476840.obj \
	$(OUT)\src\PMR\range3\unit_00478400.obj \
	$(OUT)\src\PMR\range3\unit_0047B000.obj \
	$(OUT)\src\PMR\range3\unit_00490000.obj \
	$(OUT)\src\PMR\range3\unit_0049C8F0.obj \
	$(OUT)\src\PMR\range4\unit_0049FB10.obj \
	$(OUT)\src\PMR\range4\unit_004A1070.obj \
	$(OUT)\src\PMR\range4\unit_004A15D0.obj \
	$(OUT)\src\PMR\range4\unit_004A6000.obj \
	$(OUT)\src\PMR\range4\unit_004A89F0.obj \
	$(OUT)\src\PMR\range4\unit_004B2000.obj \
	$(OUT)\src\PMR\range4\unit_004B2F00.obj \
	$(OUT)\src\PMR\range4\unit_004B3690.obj \
	$(OUT)\src\PMR\range4\unit_004B36F0.obj \
	$(OUT)\src\PMR\range4\unit_004B5000.obj \
	$(OUT)\src\PMR\range4b\unit_004B3000b.obj \
	$(OUT)\src\PMR\revisit\revisit2_gs.obj \
	$(OUT)\src\PMR\revisit\revisit2_r1.obj \
	$(OUT)\src\PMR\revisit\revisit2_r2.obj \
	$(OUT)\src\PMR\revisit\revisit2_r4.obj \
	$(OUT)\src\PMR\revisit\revisit3_r1.obj \
	$(OUT)\src\PMR\revisit\revisit3_r4.obj \
	$(OUT)\src\PMR\revisit\revisit4_r1.obj \
	$(OUT)\src\PMR\revisit\revisit_r1.obj \
	$(OUT)\src\PMR\revisit\revisit_r2.obj \
	$(OUT)\src\PMR\revisit\revisit_r3.obj \
	$(OUT)\src\PMR\revisit\revisit_r4.obj \
	$(OUT)\src\auto\auto_00400000.obj \
	$(OUT)\src\auto\auto_00420000.obj \
	$(OUT)\src\auto\auto_00430000.obj \
	$(OUT)\src\auto\auto_00440000.obj \
	$(OUT)\src\auto\auto_00450000.obj \
	$(OUT)\src\auto\auto_00460000.obj \
	$(OUT)\src\auto\auto_00470000.obj \
	$(OUT)\src\auto\auto_00490000.obj \
	$(OUT)\src\auto\auto_004A0000.obj \
	$(OUT)\src\lib4ad\sbinet.obj \
	$(OUT)\src\lib4ad\sbinet_connection.obj \
	$(OUT)\src\lib4ad\sbinet_engine.obj \
	$(OUT)\src\lib4ad\sbinet_formatter.obj \
	$(OUT)\src\lib4ad\sbinet_library.obj \
	$(OUT)\src\lib4ad\sbinet_lobby.obj \
	$(OUT)\src\lib4ad\sbinet_message.obj \
	$(OUT)\src\lib4ad\sbinet_netclass.obj \
	$(OUT)\src\lib4ad\sbinet_object.obj \
	$(OUT)\src\lib4ad\sbinet_scert.obj \
	$(OUT)\src\lib4ad\sbinet_session.obj \
	$(OUT)\src\linker\import_thunks.obj

all: $(OUT)\PMR.lib

dirs:
	@if not exist $(OUT)\src\BSLibs\Audio mkdir $(OUT)\src\BSLibs\Audio
	@if not exist $(OUT)\src\BSLibs\Audio\Win32 mkdir $(OUT)\src\BSLibs\Audio\Win32
	@if not exist $(OUT)\src\BSLibs\Core mkdir $(OUT)\src\BSLibs\Core
	@if not exist $(OUT)\src\BSLibs\Core\Win32 mkdir $(OUT)\src\BSLibs\Core\Win32
	@if not exist $(OUT)\src\BSLibs\Display mkdir $(OUT)\src\BSLibs\Display
	@if not exist $(OUT)\src\BSLibs\Display\PC mkdir $(OUT)\src\BSLibs\Display\PC
	@if not exist $(OUT)\src\BSLibs\Engine\CollisionLib mkdir $(OUT)\src\BSLibs\Engine\CollisionLib
	@if not exist $(OUT)\src\BSLibs\Engine\Core mkdir $(OUT)\src\BSLibs\Engine\Core
	@if not exist $(OUT)\src\BSLibs\Engine\Core\Win32 mkdir $(OUT)\src\BSLibs\Engine\Core\Win32
	@if not exist $(OUT)\src\BSLibs\Engine\Processes mkdir $(OUT)\src\BSLibs\Engine\Processes
	@if not exist $(OUT)\src\BSLibs\Engine\Processes\Win32 mkdir $(OUT)\src\BSLibs\Engine\Processes\Win32
	@if not exist $(OUT)\src\BSLibs\Engine\Things mkdir $(OUT)\src\BSLibs\Engine\Things
	@if not exist $(OUT)\src\BSLibs\Engine\Utilities mkdir $(OUT)\src\BSLibs\Engine\Utilities
	@if not exist $(OUT)\src\BSLibs\IO mkdir $(OUT)\src\BSLibs\IO
	@if not exist $(OUT)\src\PMR mkdir $(OUT)\src\PMR
	@if not exist $(OUT)\src\PMR\Win32 mkdir $(OUT)\src\PMR\Win32
	@if not exist $(OUT)\src\PMR\agents mkdir $(OUT)\src\PMR\agents
	@if not exist $(OUT)\src\PMR\big12 mkdir $(OUT)\src\PMR\big12
	@if not exist $(OUT)\src\PMR\big34 mkdir $(OUT)\src\PMR\big34
	@if not exist $(OUT)\src\PMR\range1 mkdir $(OUT)\src\PMR\range1
	@if not exist $(OUT)\src\PMR\range2 mkdir $(OUT)\src\PMR\range2
	@if not exist $(OUT)\src\PMR\range2b mkdir $(OUT)\src\PMR\range2b
	@if not exist $(OUT)\src\PMR\range3 mkdir $(OUT)\src\PMR\range3
	@if not exist $(OUT)\src\PMR\range4 mkdir $(OUT)\src\PMR\range4
	@if not exist $(OUT)\src\PMR\range4b mkdir $(OUT)\src\PMR\range4b
	@if not exist $(OUT)\src\PMR\revisit mkdir $(OUT)\src\PMR\revisit
	@if not exist $(OUT)\src\auto mkdir $(OUT)\src\auto
	@if not exist $(OUT)\src\lib4ad mkdir $(OUT)\src\lib4ad
	@if not exist $(OUT)\src\linker mkdir $(OUT)\src\linker

$(OUT)\PMR.lib: dirs $(OBJS)
	$(LIBEXE) /nologo /out:$@ $(OBJS)

$(OUT)\src\BSLibs\Audio\AudioLib.obj: src\BSLibs\Audio\AudioLib.cpp
	$(CC) $(CFLAGS_SND) $(INCLUDES) /Fo$@ src\BSLibs\Audio\AudioLib.cpp

$(OUT)\src\BSLibs\Audio\StreamingAudio.obj: src\BSLibs\Audio\StreamingAudio.cpp
	$(CC) $(CFLAGS_SND) $(INCLUDES) /Fo$@ src\BSLibs\Audio\StreamingAudio.cpp

$(OUT)\src\BSLibs\Audio\Win32\AudioLib_.obj: src\BSLibs\Audio\Win32\AudioLib_.cpp
	$(CC) $(CFLAGS_SND) $(INCLUDES) /Fo$@ src\BSLibs\Audio\Win32\AudioLib_.cpp

$(OUT)\src\BSLibs\Audio\Win32\StreamingAudio_.obj: src\BSLibs\Audio\Win32\StreamingAudio_.cpp
	$(CC) $(CFLAGS_SND) $(INCLUDES) /Fo$@ src\BSLibs\Audio\Win32\StreamingAudio_.cpp

$(OUT)\src\BSLibs\Core\BSPN0.obj: src\BSLibs\Core\BSPN0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Core\BSPN0.cpp

$(OUT)\src\BSLibs\Core\CmdLine.obj: src\BSLibs\Core\CmdLine.cpp
	$(CC) $(CFLAGS_OX_GF_GS) $(INCLUDES) /Fo$@ src\BSLibs\Core\CmdLine.cpp

$(OUT)\src\BSLibs\Core\INIParser.obj: src\BSLibs\Core\INIParser.cpp
	$(CC) $(CFLAGS_GF) $(INCLUDES) /Fo$@ src\BSLibs\Core\INIParser.cpp

$(OUT)\src\BSLibs\Core\Memory.obj: src\BSLibs\Core\Memory.cpp
	$(CC) $(CFLAGS_OX_OB1) $(INCLUDES) /Fo$@ src\BSLibs\Core\Memory.cpp

$(OUT)\src\BSLibs\Core\SBMath.obj: src\BSLibs\Core\SBMath.cpp
	$(CC) $(CFLAGS_GF_GS_OB1) $(INCLUDES) /Fo$@ src\BSLibs\Core\SBMath.cpp

$(OUT)\src\BSLibs\Core\SbClasses.obj: src\BSLibs\Core\SbClasses.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Core\SbClasses.cpp

$(OUT)\src\BSLibs\Core\TimeHandler.obj: src\BSLibs\Core\TimeHandler.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Core\TimeHandler.cpp

$(OUT)\src\BSLibs\Core\UTF8.obj: src\BSLibs\Core\UTF8.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Core\UTF8.cpp

$(OUT)\src\BSLibs\Core\Win32\SBMath_.obj: src\BSLibs\Core\Win32\SBMath_.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Core\Win32\SBMath_.cpp

$(OUT)\src\BSLibs\Core\Win32\TimeHandler_.obj: src\BSLibs\Core\Win32\TimeHandler_.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Core\Win32\TimeHandler_.cpp

$(OUT)\src\BSLibs\Core\strlcpy.obj: src\BSLibs\Core\strlcpy.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Core\strlcpy.cpp

$(OUT)\src\BSLibs\Display\Animation.obj: src\BSLibs\Display\Animation.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\Animation.cpp

$(OUT)\src\BSLibs\Display\Display.obj: src\BSLibs\Display\Display.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\Display.cpp

$(OUT)\src\BSLibs\Display\DrawCmdManager.obj: src\BSLibs\Display\DrawCmdManager.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\DrawCmdManager.cpp

$(OUT)\src\BSLibs\Display\FontManager.obj: src\BSLibs\Display\FontManager.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\BSLibs\Display\FontManager.cpp

$(OUT)\src\BSLibs\Display\GFX.obj: src\BSLibs\Display\GFX.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\GFX.cpp

$(OUT)\src\BSLibs\Display\Image_DXTC.obj: src\BSLibs\Display\Image_DXTC.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\Image_DXTC.cpp

$(OUT)\src\BSLibs\Display\Interface.obj: src\BSLibs\Display\Interface.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\Interface.cpp

$(OUT)\src\BSLibs\Display\LightStateManager.obj: src\BSLibs\Display\LightStateManager.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\LightStateManager.cpp

$(OUT)\src\BSLibs\Display\PC\Display_GL.obj: src\BSLibs\Display\PC\Display_GL.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\Display_GL.cpp

$(OUT)\src\BSLibs\Display\PC\Display_PC.obj: src\BSLibs\Display\PC\Display_PC.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\Display_PC.cpp

$(OUT)\src\BSLibs\Display\PC\GFX_PC.obj: src\BSLibs\Display\PC\GFX_PC.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\GFX_PC.cpp

$(OUT)\src\BSLibs\Display\PC\GFX_PSP.obj: src\BSLibs\Display\PC\GFX_PSP.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\GFX_PSP.cpp

$(OUT)\src\BSLibs\Display\PC\GLExtensions.obj: src\BSLibs\Display\PC\GLExtensions.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\GLExtensions.cpp

$(OUT)\src\BSLibs\Display\PC\Interface_PC.obj: src\BSLibs\Display\PC\Interface_PC.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\Interface_PC.cpp

$(OUT)\src\BSLibs\Display\PC\RenderStateManager_PC.obj: src\BSLibs\Display\PC\RenderStateManager_PC.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\RenderStateManager_PC.cpp

$(OUT)\src\BSLibs\Display\PC\ShaderManager_GL.obj: src\BSLibs\Display\PC\ShaderManager_GL.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\ShaderManager_GL.cpp

$(OUT)\src\BSLibs\Display\PC\ShaderManager_GL_EXT.obj: src\BSLibs\Display\PC\ShaderManager_GL_EXT.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\ShaderManager_GL_EXT.cpp

$(OUT)\src\BSLibs\Display\PC\ShaderManager_GL_NV.obj: src\BSLibs\Display\PC\ShaderManager_GL_NV.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\ShaderManager_GL_NV.cpp

$(OUT)\src\BSLibs\Display\PC\ShaderManager_PC.obj: src\BSLibs\Display\PC\ShaderManager_PC.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\ShaderManager_PC.cpp

$(OUT)\src\BSLibs\Display\PC\TextureManager_GL.obj: src\BSLibs\Display\PC\TextureManager_GL.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\TextureManager_GL.cpp

$(OUT)\src\BSLibs\Display\PC\TextureManager_PC.obj: src\BSLibs\Display\PC\TextureManager_PC.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\TextureManager_PC.cpp

$(OUT)\src\BSLibs\Display\PC\Viewport_GL.obj: src\BSLibs\Display\PC\Viewport_GL.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\Viewport_GL.cpp

$(OUT)\src\BSLibs\Display\PC\Viewport_PC.obj: src\BSLibs\Display\PC\Viewport_PC.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\PC\Viewport_PC.cpp

$(OUT)\src\BSLibs\Display\RenderStateManager.obj: src\BSLibs\Display\RenderStateManager.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\RenderStateManager.cpp

$(OUT)\src\BSLibs\Display\SceneManager.obj: src\BSLibs\Display\SceneManager.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\SceneManager.cpp

$(OUT)\src\BSLibs\Display\ShaderManager.obj: src\BSLibs\Display\ShaderManager.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\ShaderManager.cpp

$(OUT)\src\BSLibs\Display\Text.obj: src\BSLibs\Display\Text.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\Text.cpp

$(OUT)\src\BSLibs\Display\TextureManager.obj: src\BSLibs\Display\TextureManager.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Display\TextureManager.cpp

$(OUT)\src\BSLibs\Display\Viewport.obj: src\BSLibs\Display\Viewport.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Display\Viewport.cpp

$(OUT)\src\BSLibs\Engine\CollisionLib\CollisionManager.obj: src\BSLibs\Engine\CollisionLib\CollisionManager.cpp
	$(CC) $(CFLAGS_NOEH) $(INCLUDES) /Fo$@ src\BSLibs\Engine\CollisionLib\CollisionManager.cpp

$(OUT)\src\BSLibs\Engine\Core\DataChunk.obj: src\BSLibs\Engine\Core\DataChunk.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\DataChunk.cpp

$(OUT)\src\BSLibs\Engine\Core\DataGamePackLoad_Base.obj: src\BSLibs\Engine\Core\DataGamePackLoad_Base.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\DataGamePackLoad_Base.cpp

$(OUT)\src\BSLibs\Engine\Core\DrivingFFModel.obj: src\BSLibs\Engine\Core\DrivingFFModel.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\DrivingFFModel.cpp

$(OUT)\src\BSLibs\Engine\Core\ExtractKey.obj: src\BSLibs\Engine\Core\ExtractKey.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\ExtractKey.cpp

$(OUT)\src\BSLibs\Engine\Core\ForceFeedbackModel.obj: src\BSLibs\Engine\Core\ForceFeedbackModel.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\ForceFeedbackModel.cpp

$(OUT)\src\BSLibs\Engine\Core\GeometryHandler.obj: src\BSLibs\Engine\Core\GeometryHandler.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\GeometryHandler.cpp

$(OUT)\src\BSLibs\Engine\Core\IType.obj: src\BSLibs\Engine\Core\IType.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\IType.cpp

$(OUT)\src\BSLibs\Engine\Core\MatrixCache.obj: src\BSLibs\Engine\Core\MatrixCache.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\MatrixCache.cpp

$(OUT)\src\BSLibs\Engine\Core\ProcessManager.obj: src\BSLibs\Engine\Core\ProcessManager.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\ProcessManager.cpp

$(OUT)\src\BSLibs\Engine\Core\Random.obj: src\BSLibs\Engine\Core\Random.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\Random.cpp

$(OUT)\src\BSLibs\Engine\Core\ShaderHolder.obj: src\BSLibs\Engine\Core\ShaderHolder.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\ShaderHolder.cpp

$(OUT)\src\BSLibs\Engine\Core\SoundManager.obj: src\BSLibs\Engine\Core\SoundManager.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\SoundManager.cpp

$(OUT)\src\BSLibs\Engine\Core\StateManager.obj: src\BSLibs\Engine\Core\StateManager.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\StateManager.cpp

$(OUT)\src\BSLibs\Engine\Core\TIFF.obj: src\BSLibs\Engine\Core\TIFF.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\TIFF.cpp

$(OUT)\src\BSLibs\Engine\Core\TimeService.obj: src\BSLibs\Engine\Core\TimeService.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\TimeService.cpp

$(OUT)\src\BSLibs\Engine\Core\Win32\DataGamePackLoad_Base_.obj: src\BSLibs\Engine\Core\Win32\DataGamePackLoad_Base_.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\Win32\DataGamePackLoad_Base_.cpp

$(OUT)\src\BSLibs\Engine\Core\Win32\StateManager_.obj: src\BSLibs\Engine\Core\Win32\StateManager_.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Core\Win32\StateManager_.cpp

$(OUT)\src\BSLibs\Engine\Processes\BulletHoles_Process.obj: src\BSLibs\Engine\Processes\BulletHoles_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\BulletHoles_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\Collisions_Process.obj: src\BSLibs\Engine\Processes\Collisions_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Collisions_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\Coronas_Process.obj: src\BSLibs\Engine\Processes\Coronas_Process.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Coronas_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\DynamicObjectManager_Process.obj: src\BSLibs\Engine\Processes\DynamicObjectManager_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\DynamicObjectManager_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\FileStreaming_Process.obj: src\BSLibs\Engine\Processes\FileStreaming_Process.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\FileStreaming_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\Flashes_Process.obj: src\BSLibs\Engine\Processes\Flashes_Process.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Flashes_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\ForceFeedback_Process.obj: src\BSLibs\Engine\Processes\ForceFeedback_Process.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\ForceFeedback_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\Input_Process.obj: src\BSLibs\Engine\Processes\Input_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Input_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\InterfaceObject.obj: src\BSLibs\Engine\Processes\InterfaceObject.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\InterfaceObject.cpp

$(OUT)\src\BSLibs\Engine\Processes\LensFlare_Process.obj: src\BSLibs\Engine\Processes\LensFlare_Process.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\LensFlare_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\Lights_Process.obj: src\BSLibs\Engine\Processes\Lights_Process.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Lights_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\Lines_Process.obj: src\BSLibs\Engine\Processes\Lines_Process.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Lines_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\NavPoints_Process.obj: src\BSLibs\Engine\Processes\NavPoints_Process.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\NavPoints_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\NetInstance.obj: src\BSLibs\Engine\Processes\NetInstance.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\NetInstance.cpp

$(OUT)\src\BSLibs\Engine\Processes\Particles_Process.obj: src\BSLibs\Engine\Processes\Particles_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Particles_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\Players_Process.obj: src\BSLibs\Engine\Processes\Players_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Players_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\SoundManager_Process.obj: src\BSLibs\Engine\Processes\SoundManager_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\SoundManager_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\SphereTree_Process.obj: src\BSLibs\Engine\Processes\SphereTree_Process.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\SphereTree_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\SurfaceParticles_Process.obj: src\BSLibs\Engine\Processes\SurfaceParticles_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\SurfaceParticles_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\TextConsole_Process.obj: src\BSLibs\Engine\Processes\TextConsole_Process.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\TextConsole_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\ThingLights_Process.obj: src\BSLibs\Engine\Processes\ThingLights_Process.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\ThingLights_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\ThingList.obj: src\BSLibs\Engine\Processes\ThingList.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\ThingList.cpp

$(OUT)\src\BSLibs\Engine\Processes\ThingManager_Process.obj: src\BSLibs\Engine\Processes\ThingManager_Process.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\ThingManager_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\ThingSource_Base.obj: src\BSLibs\Engine\Processes\ThingSource_Base.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\ThingSource_Base.cpp

$(OUT)\src\BSLibs\Engine\Processes\Thing_Base.obj: src\BSLibs\Engine\Processes\Thing_Base.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Thing_Base.cpp

$(OUT)\src\BSLibs\Engine\Processes\Tiles_Process.obj: src\BSLibs\Engine\Processes\Tiles_Process.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Tiles_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\TimeHandler_Process.obj: src\BSLibs\Engine\Processes\TimeHandler_Process.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\TimeHandler_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\Trails_Process.obj: src\BSLibs\Engine\Processes\Trails_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Trails_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\VertexColorSequence_Process.obj: src\BSLibs\Engine\Processes\VertexColorSequence_Process.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\VertexColorSequence_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\ViewManager_Process.obj: src\BSLibs\Engine\Processes\ViewManager_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\ViewManager_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\Volumes_Process.obj: src\BSLibs\Engine\Processes\Volumes_Process.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Volumes_Process.cpp

$(OUT)\src\BSLibs\Engine\Processes\Win32\GameSettings_Process_.obj: src\BSLibs\Engine\Processes\Win32\GameSettings_Process_.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Processes\Win32\GameSettings_Process_.cpp

$(OUT)\src\BSLibs\Engine\Things\ThingSource_Critter.obj: src\BSLibs\Engine\Things\ThingSource_Critter.cpp
	$(CC) $(CFLAGS_GS_OB1) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\ThingSource_Critter.cpp

$(OUT)\src\BSLibs\Engine\Things\ThingSource_Item.obj: src\BSLibs\Engine\Things\ThingSource_Item.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\ThingSource_Item.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Attach.obj: src\BSLibs\Engine\Things\Thing_Attach.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Attach.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Critter.obj: src\BSLibs\Engine\Things\Thing_Critter.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Critter.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Debris.obj: src\BSLibs\Engine\Things\Thing_Debris.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Debris.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Destructible.obj: src\BSLibs\Engine\Things\Thing_Destructible.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Destructible.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Destructible_Movable.obj: src\BSLibs\Engine\Things\Thing_Destructible_Movable.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Destructible_Movable.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Destructible_PhysicalObject.obj: src\BSLibs\Engine\Things\Thing_Destructible_PhysicalObject.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Destructible_PhysicalObject.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Emitter.obj: src\BSLibs\Engine\Things\Thing_Emitter.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Emitter.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_EventSequence.obj: src\BSLibs\Engine\Things\Thing_EventSequence.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_EventSequence.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Item.obj: src\BSLibs\Engine\Things\Thing_Item.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Item.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Lightning.obj: src\BSLibs\Engine\Things\Thing_Lightning.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Lightning.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Looker.obj: src\BSLibs\Engine\Things\Thing_Looker.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Looker.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Projectile.obj: src\BSLibs\Engine\Things\Thing_Projectile.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Projectile.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_RadarBlip.obj: src\BSLibs\Engine\Things\Thing_RadarBlip.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_RadarBlip.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_SoundSequence.obj: src\BSLibs\Engine\Things\Thing_SoundSequence.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_SoundSequence.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_Tracer.obj: src\BSLibs\Engine\Things\Thing_Tracer.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_Tracer.cpp

$(OUT)\src\BSLibs\Engine\Things\Thing_WildCard.obj: src\BSLibs\Engine\Things\Thing_WildCard.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Things\Thing_WildCard.cpp

$(OUT)\src\BSLibs\Engine\Utilities\OBoxHolder.obj: src\BSLibs\Engine\Utilities\OBoxHolder.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Utilities\OBoxHolder.cpp

$(OUT)\src\BSLibs\Engine\Utilities\OConvexHullHolder.obj: src\BSLibs\Engine\Utilities\OConvexHullHolder.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\Engine\Utilities\OConvexHullHolder.cpp

$(OUT)\src\BSLibs\IO\InputDevice.obj: src\BSLibs\IO\InputDevice.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\IO\InputDevice.cpp

$(OUT)\src\BSLibs\IO\InputManager.obj: src\BSLibs\IO\InputManager.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\BSLibs\IO\InputManager.cpp

$(OUT)\src\BSLibs\IO\InputSet.obj: src\BSLibs\IO\InputSet.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\BSLibs\IO\InputSet.cpp

$(OUT)\src\PMR\AI_Battle.obj: src\PMR\AI_Battle.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\AI_Battle.cpp

$(OUT)\src\PMR\AI_Race.obj: src\PMR\AI_Race.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\AI_Race.cpp

$(OUT)\src\PMR\ActionManager_Process_Game.obj: src\PMR\ActionManager_Process_Game.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\ActionManager_Process_Game.cpp

$(OUT)\src\PMR\ButtonMap.obj: src\PMR\ButtonMap.cpp
	$(CC) $(CFLAGS_GF) $(INCLUDES) /Fo$@ src\PMR\ButtonMap.cpp

$(OUT)\src\PMR\Game.obj: src\PMR\Game.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\PMR\Game.cpp

$(OUT)\src\PMR\GameSettings_Process_Game.obj: src\PMR\GameSettings_Process_Game.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\PMR\GameSettings_Process_Game.cpp

$(OUT)\src\PMR\GhostKartData.obj: src\PMR\GhostKartData.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\GhostKartData.cpp

$(OUT)\src\PMR\InterfaceManager_Process_Game.obj: src\PMR\InterfaceManager_Process_Game.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\InterfaceManager_Process_Game.cpp

$(OUT)\src\PMR\Main.obj: src\PMR\Main.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\Main.cpp

$(OUT)\src\PMR\Network_Process_Game.obj: src\PMR\Network_Process_Game.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\Network_Process_Game.cpp

$(OUT)\src\PMR\Player_PMR_TrackLogic.obj: src\PMR\Player_PMR_TrackLogic.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\Player_PMR_TrackLogic.cpp

$(OUT)\src\PMR\Players_Process_PMR.obj: src\PMR\Players_Process_PMR.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\Players_Process_PMR.cpp

$(OUT)\src\PMR\State_Game.obj: src\PMR\State_Game.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\PMR\State_Game.cpp

$(OUT)\src\PMR\State_GameManager.obj: src\PMR\State_GameManager.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\State_GameManager.cpp

$(OUT)\src\PMR\State_Movie.obj: src\PMR\State_Movie.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\State_Movie.cpp

$(OUT)\src\PMR\State_Shutdown.obj: src\PMR\State_Shutdown.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\State_Shutdown.cpp

$(OUT)\src\PMR\State_TitleScreen.obj: src\PMR\State_TitleScreen.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\State_TitleScreen.cpp

$(OUT)\src\PMR\Thing_PMR_Kart_Base.obj: src\PMR\Thing_PMR_Kart_Base.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\Thing_PMR_Kart_Base.cpp

$(OUT)\src\PMR\Triggers_Process_Game.obj: src\PMR\Triggers_Process_Game.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\Triggers_Process_Game.cpp

$(OUT)\src\PMR\Win32\GameSettings_Process_Game_.obj: src\PMR\Win32\GameSettings_Process_Game_.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\PMR\Win32\GameSettings_Process_Game_.cpp

$(OUT)\src\PMR\agents\b2_00414000.obj: src\PMR\agents\b2_00414000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b2_00414000.cpp

$(OUT)\src\PMR\agents\b2_00430000.obj: src\PMR\agents\b2_00430000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b2_00430000.cpp

$(OUT)\src\PMR\agents\b2_PMRKartCamera.obj: src\PMR\agents\b2_PMRKartCamera.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b2_PMRKartCamera.cpp

$(OUT)\src\PMR\agents\b2_Thing_PMR_Critter.obj: src\PMR\agents\b2_Thing_PMR_Critter.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b2_Thing_PMR_Critter.cpp

$(OUT)\src\PMR\agents\b2_Thing_PMR_Kart.obj: src\PMR\agents\b2_Thing_PMR_Kart.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b2_Thing_PMR_Kart.cpp

$(OUT)\src\PMR\agents\b2_Thing_PMR_Kart_Manager.obj: src\PMR\agents\b2_Thing_PMR_Kart_Manager.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b2_Thing_PMR_Kart_Manager.cpp

$(OUT)\src\PMR\agents\b3_ActionManager.obj: src\PMR\agents\b3_ActionManager.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b3_ActionManager.cpp

$(OUT)\src\PMR\agents\b3_Collisions.obj: src\PMR\agents\b3_Collisions.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b3_Collisions.cpp

$(OUT)\src\PMR\agents\b3_GameSettings.obj: src\PMR\agents\b3_GameSettings.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b3_GameSettings.cpp

$(OUT)\src\PMR\agents\b3_Misc.obj: src\PMR\agents\b3_Misc.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b3_Misc.cpp

$(OUT)\src\PMR\agents\b3_Motion.obj: src\PMR\agents\b3_Motion.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b3_Motion.cpp

$(OUT)\src\PMR\agents\b3_Net.obj: src\PMR\agents\b3_Net.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b3_Net.cpp

$(OUT)\src\PMR\agents\b4_CameraStack.obj: src\PMR\agents\b4_CameraStack.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b4_CameraStack.cpp

$(OUT)\src\PMR\agents\b4_InterfaceManager_Process.obj: src\PMR\agents\b4_InterfaceManager_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b4_InterfaceManager_Process.cpp

$(OUT)\src\PMR\agents\b4_Network_Process.obj: src\PMR\agents\b4_Network_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b4_Network_Process.cpp

$(OUT)\src\PMR\agents\b4_Triggers_Process.obj: src\PMR\agents\b4_Triggers_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b4_Triggers_Process.cpp

$(OUT)\src\PMR\agents\b4_World_Process.obj: src\PMR\agents\b4_World_Process.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b4_World_Process.cpp

$(OUT)\src\PMR\agents\b6_input.obj: src\PMR\agents\b6_input.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\b6_input.cpp

$(OUT)\src\PMR\agents\b6_process.obj: src\PMR\agents\b6_process.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\b6_process.cpp

$(OUT)\src\PMR\agents\b7_things.obj: src\PMR\agents\b7_things.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b7_things.cpp

$(OUT)\src\PMR\agents\b9_interval.obj: src\PMR\agents\b9_interval.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\b9_interval.cpp

$(OUT)\src\PMR\agents\b9_misc.obj: src\PMR\agents\b9_misc.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\b9_misc.cpp

$(OUT)\src\PMR\agents\m2_0040ACC0.obj: src\PMR\agents\m2_0040ACC0.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\m2_0040ACC0.cpp

$(OUT)\src\PMR\agents\m5_004243F0.obj: src\PMR\agents\m5_004243F0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\m5_004243F0.cpp

$(OUT)\src\PMR\agents\r10_drawrect.obj: src\PMR\agents\r10_drawrect.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r10_drawrect.cpp

$(OUT)\src\PMR\agents\r10_gs.obj: src\PMR\agents\r10_gs.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\PMR\agents\r10_gs.cpp

$(OUT)\src\PMR\agents\r10_setvar.obj: src\PMR\agents\r10_setvar.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r10_setvar.cpp

$(OUT)\src\PMR\agents\r11_gs.obj: src\PMR\agents\r11_gs.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\PMR\agents\r11_gs.cpp

$(OUT)\src\PMR\agents\r1_0041EBA0.obj: src\PMR\agents\r1_0041EBA0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r1_0041EBA0.cpp

$(OUT)\src\PMR\agents\r1_00422E90.obj: src\PMR\agents\r1_00422E90.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r1_00422E90.cpp

$(OUT)\src\PMR\agents\r1_004230B0.obj: src\PMR\agents\r1_004230B0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r1_004230B0.cpp

$(OUT)\src\PMR\agents\r2_42A910.obj: src\PMR\agents\r2_42A910.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r2_42A910.cpp

$(OUT)\src\PMR\agents\r2_42DC10.obj: src\PMR\agents\r2_42DC10.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r2_42DC10.cpp

$(OUT)\src\PMR\agents\r2_430290.obj: src\PMR\agents\r2_430290.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r2_430290.cpp

$(OUT)\src\PMR\agents\r2_4365B0.obj: src\PMR\agents\r2_4365B0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r2_4365B0.cpp

$(OUT)\src\PMR\agents\r2_437B20.obj: src\PMR\agents\r2_437B20.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r2_437B20.cpp

$(OUT)\src\PMR\agents\r2_439100.obj: src\PMR\agents\r2_439100.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r2_439100.cpp

$(OUT)\src\PMR\agents\r3_0043D920.obj: src\PMR\agents\r3_0043D920.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r3_0043D920.cpp

$(OUT)\src\PMR\agents\r3_004450A0.obj: src\PMR\agents\r3_004450A0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r3_004450A0.cpp

$(OUT)\src\PMR\agents\r3_00449100.obj: src\PMR\agents\r3_00449100.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r3_00449100.cpp

$(OUT)\src\PMR\agents\r3_00449670.obj: src\PMR\agents\r3_00449670.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r3_00449670.cpp

$(OUT)\src\PMR\agents\r3_004550E0.obj: src\PMR\agents\r3_004550E0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r3_004550E0.cpp

$(OUT)\src\PMR\agents\r3_script.obj: src\PMR\agents\r3_script.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r3_script.cpp

$(OUT)\src\PMR\agents\r5_action.obj: src\PMR\agents\r5_action.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r5_action.cpp

$(OUT)\src\PMR\agents\r6_bodyiter.obj: src\PMR\agents\r6_bodyiter.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r6_bodyiter.cpp

$(OUT)\src\PMR\agents\r6_boxsweep.obj: src\PMR\agents\r6_boxsweep.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r6_boxsweep.cpp

$(OUT)\src\PMR\agents\r7_00496920.obj: src\PMR\agents\r7_00496920.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r7_00496920.cpp

$(OUT)\src\PMR\agents\r7_0049A7F0.obj: src\PMR\agents\r7_0049A7F0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r7_0049A7F0.cpp

$(OUT)\src\PMR\agents\r7_004A8B10.obj: src\PMR\agents\r7_004A8B10.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r7_004A8B10.cpp

$(OUT)\src\PMR\agents\r7_004AB040.obj: src\PMR\agents\r7_004AB040.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r7_004AB040.cpp

$(OUT)\src\PMR\agents\r7_004AC9C0.obj: src\PMR\agents\r7_004AC9C0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r7_004AC9C0.cpp

$(OUT)\src\PMR\agents\r9_4299D0.obj: src\PMR\agents\r9_4299D0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r9_4299D0.cpp

$(OUT)\src\PMR\agents\r9_42A4D0.obj: src\PMR\agents\r9_42A4D0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r9_42A4D0.cpp

$(OUT)\src\PMR\agents\r9_432A30.obj: src\PMR\agents\r9_432A30.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r9_432A30.cpp

$(OUT)\src\PMR\agents\r9_433C70.obj: src\PMR\agents\r9_433C70.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r9_433C70.cpp

$(OUT)\src\PMR\agents\r9_437950.obj: src\PMR\agents\r9_437950.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\r9_437950.cpp

$(OUT)\src\PMR\agents\w1_004246F0.obj: src\PMR\agents\w1_004246F0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\w1_004246F0.cpp

$(OUT)\src\PMR\agents\w1_004251F0.obj: src\PMR\agents\w1_004251F0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\w1_004251F0.cpp

$(OUT)\src\PMR\agents\w1_0042C8B0.obj: src\PMR\agents\w1_0042C8B0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\w1_0042C8B0.cpp

$(OUT)\src\PMR\agents\w1_NetTypeLib.obj: src\PMR\agents\w1_NetTypeLib.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\w1_NetTypeLib.cpp

$(OUT)\src\PMR\agents\w1_gs.obj: src\PMR\agents\w1_gs.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\PMR\agents\w1_gs.cpp

$(OUT)\src\PMR\agents\w2_0044AD70.obj: src\PMR\agents\w2_0044AD70.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\w2_0044AD70.cpp

$(OUT)\src\PMR\agents\w2_00461AA0.obj: src\PMR\agents\w2_00461AA0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\w2_00461AA0.cpp

$(OUT)\src\PMR\agents\w2_NetStateManager_gs.obj: src\PMR\agents\w2_NetStateManager_gs.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\PMR\agents\w2_NetStateManager_gs.cpp

$(OUT)\src\PMR\agents\w2_Thing_PMR_Kart.obj: src\PMR\agents\w2_Thing_PMR_Kart.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\w2_Thing_PMR_Kart.cpp

$(OUT)\src\PMR\agents\w2_net_interfaces.obj: src\PMR\agents\w2_net_interfaces.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\w2_net_interfaces.cpp

$(OUT)\src\PMR\agents\w3_0049DFF0.obj: src\PMR\agents\w3_0049DFF0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\w3_0049DFF0.cpp

$(OUT)\src\PMR\agents\w3_gs.obj: src\PMR\agents\w3_gs.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\PMR\agents\w3_gs.cpp

$(OUT)\src\PMR\agents\w5_InputManager.obj: src\PMR\agents\w5_InputManager.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\w5_InputManager.cpp

$(OUT)\src\PMR\agents\w5_ThingSource_Projectile.obj: src\PMR\agents\w5_ThingSource_Projectile.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\agents\w5_ThingSource_Projectile.cpp

$(OUT)\src\PMR\agents\w5_WndProc.obj: src\PMR\agents\w5_WndProc.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\agents\w5_WndProc.cpp

$(OUT)\src\PMR\big12\Kart_CheckTeleport.obj: src\PMR\big12\Kart_CheckTeleport.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Kart_CheckTeleport.cpp

$(OUT)\src\PMR\big12\Kart_SetAnimState.obj: src\PMR\big12\Kart_SetAnimState.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Kart_SetAnimState.cpp

$(OUT)\src\PMR\big12\Kart_SetModel.obj: src\PMR\big12\Kart_SetModel.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Kart_SetModel.cpp

$(OUT)\src\PMR\big12\Kart_SuspStep.obj: src\PMR\big12\Kart_SuspStep.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Kart_SuspStep.cpp

$(OUT)\src\PMR\big12\Kart_Update.obj: src\PMR\big12\Kart_Update.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Kart_Update.cpp

$(OUT)\src\PMR\big12\Kart_UpdateMain.obj: src\PMR\big12\Kart_UpdateMain.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Kart_UpdateMain.cpp

$(OUT)\src\PMR\big12\Particles_Advance.obj: src\PMR\big12\Particles_Advance.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Particles_Advance.cpp

$(OUT)\src\PMR\big12\Particles_EmitAnimated.obj: src\PMR\big12\Particles_EmitAnimated.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Particles_EmitAnimated.cpp

$(OUT)\src\PMR\big12\Rope_Step.obj: src\PMR\big12\Rope_Step.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Rope_Step.cpp

$(OUT)\src\PMR\big12\ScriptMgr_EvalPart.obj: src\PMR\big12\ScriptMgr_EvalPart.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\ScriptMgr_EvalPart.cpp

$(OUT)\src\PMR\big12\Settings.obj: src\PMR\big12\Settings.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Settings.cpp

$(OUT)\src\PMR\big12\Thing_Step.obj: src\PMR\big12\Thing_Step.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\big12\Thing_Step.cpp

$(OUT)\src\PMR\big12\Thing_SweepThing.obj: src\PMR\big12\Thing_SweepThing.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Thing_SweepThing.cpp

$(OUT)\src\PMR\big12\Triggers_Tick.obj: src\PMR\big12\Triggers_Tick.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big12\Triggers_Tick.cpp

$(OUT)\src\PMR\big12\gs_big12.obj: src\PMR\big12\gs_big12.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\PMR\big12\gs_big12.cpp

$(OUT)\src\PMR\big34\box_segment_004A92B0.obj: src\PMR\big34\box_segment_004A92B0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big34\box_segment_004A92B0.cpp

$(OUT)\src\PMR\big34\box_sweep_004A9F80.obj: src\PMR\big34\box_sweep_004A9F80.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big34\box_sweep_004A9F80.cpp

$(OUT)\src\PMR\big34\bsp_trace_004A7870.obj: src\PMR\big34\bsp_trace_004A7870.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big34\bsp_trace_004A7870.cpp

$(OUT)\src\PMR\big34\bump_base_004958F0.obj: src\PMR\big34\bump_base_004958F0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big34\bump_base_004958F0.cpp

$(OUT)\src\PMR\big34\critter_init_00499C90.obj: src\PMR\big34\critter_init_00499C90.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big34\critter_init_00499C90.cpp

$(OUT)\src\PMR\big34\critter_turn_00493860.obj: src\PMR\big34\critter_turn_00493860.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big34\critter_turn_00493860.cpp

$(OUT)\src\PMR\big34\gs_big34.obj: src\PMR\big34\gs_big34.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\PMR\big34\gs_big34.cpp

$(OUT)\src\PMR\big34\sound_voice_0049EC00.obj: src\PMR\big34\sound_voice_0049EC00.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\big34\sound_voice_0049EC00.cpp

$(OUT)\src\PMR\ghidra_tails.obj: src\PMR\ghidra_tails.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\ghidra_tails.cpp

$(OUT)\src\PMR\range1\fixed_array.obj: src\PMR\range1\fixed_array.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range1\fixed_array.cpp

$(OUT)\src\PMR\range1\gs_range1.obj: src\PMR\range1\gs_range1.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\PMR\range1\gs_range1.cpp

$(OUT)\src\PMR\range1\unit_00401000.obj: src\PMR\range1\unit_00401000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range1\unit_00401000.cpp

$(OUT)\src\PMR\range1\unit_00410000.obj: src\PMR\range1\unit_00410000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range1\unit_00410000.cpp

$(OUT)\src\PMR\range1\unit_00420000.obj: src\PMR\range1\unit_00420000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range1\unit_00420000.cpp

$(OUT)\src\PMR\range1\unit_00430000.obj: src\PMR\range1\unit_00430000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range1\unit_00430000.cpp

$(OUT)\src\PMR\range2\fixed_array_r2.obj: src\PMR\range2\fixed_array_r2.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range2\fixed_array_r2.cpp

$(OUT)\src\PMR\range2\gs_range2.obj: src\PMR\range2\gs_range2.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\PMR\range2\gs_range2.cpp

$(OUT)\src\PMR\range2\unit_00440000.obj: src\PMR\range2\unit_00440000.cpp
	$(CC) $(CFLAGS_GF) $(INCLUDES) /Fo$@ src\PMR\range2\unit_00440000.cpp

$(OUT)\src\PMR\range2\unit_00450000.obj: src\PMR\range2\unit_00450000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range2\unit_00450000.cpp

$(OUT)\src\PMR\range2\unit_00460000.obj: src\PMR\range2\unit_00460000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range2\unit_00460000.cpp

$(OUT)\src\PMR\range2b\gs_range2b.obj: src\PMR\range2b\gs_range2b.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\PMR\range2b\gs_range2b.cpp

$(OUT)\src\PMR\range2b\script_00454370.obj: src\PMR\range2b\script_00454370.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range2b\script_00454370.cpp

$(OUT)\src\PMR\range2b\triggers_004526C0.obj: src\PMR\range2b\triggers_004526C0.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range2b\triggers_004526C0.cpp

$(OUT)\src\PMR\range2b\unit_00450000b.obj: src\PMR\range2b\unit_00450000b.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range2b\unit_00450000b.cpp

$(OUT)\src\PMR\range3\gs_0046B000.obj: src\PMR\range3\gs_0046B000.cpp
	$(CC) $(CFLAGS_GF_GS) $(INCLUDES) /Fo$@ src\PMR\range3\gs_0046B000.cpp

$(OUT)\src\PMR\range3\unit_0046A000.obj: src\PMR\range3\unit_0046A000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range3\unit_0046A000.cpp

$(OUT)\src\PMR\range3\unit_0046B3D0.obj: src\PMR\range3\unit_0046B3D0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\range3\unit_0046B3D0.cpp

$(OUT)\src\PMR\range3\unit_00470000.obj: src\PMR\range3\unit_00470000.cpp
	$(CC) $(CFLAGS_GF) $(INCLUDES) /Fo$@ src\PMR\range3\unit_00470000.cpp

$(OUT)\src\PMR\range3\unit_00476840.obj: src\PMR\range3\unit_00476840.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\range3\unit_00476840.cpp

$(OUT)\src\PMR\range3\unit_00478400.obj: src\PMR\range3\unit_00478400.cpp
	$(CC) $(CFLAGS_GF) $(INCLUDES) /Fo$@ src\PMR\range3\unit_00478400.cpp

$(OUT)\src\PMR\range3\unit_0047B000.obj: src\PMR\range3\unit_0047B000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range3\unit_0047B000.cpp

$(OUT)\src\PMR\range3\unit_00490000.obj: src\PMR\range3\unit_00490000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range3\unit_00490000.cpp

$(OUT)\src\PMR\range3\unit_0049C8F0.obj: src\PMR\range3\unit_0049C8F0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\range3\unit_0049C8F0.cpp

$(OUT)\src\PMR\range4\unit_0049FB10.obj: src\PMR\range4\unit_0049FB10.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range4\unit_0049FB10.cpp

$(OUT)\src\PMR\range4\unit_004A1070.obj: src\PMR\range4\unit_004A1070.cpp
	$(CC) $(CFLAGS_NOEH) $(INCLUDES) /Fo$@ src\PMR\range4\unit_004A1070.cpp

$(OUT)\src\PMR\range4\unit_004A15D0.obj: src\PMR\range4\unit_004A15D0.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\range4\unit_004A15D0.cpp

$(OUT)\src\PMR\range4\unit_004A6000.obj: src\PMR\range4\unit_004A6000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range4\unit_004A6000.cpp

$(OUT)\src\PMR\range4\unit_004A89F0.obj: src\PMR\range4\unit_004A89F0.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range4\unit_004A89F0.cpp

$(OUT)\src\PMR\range4\unit_004B2000.obj: src\PMR\range4\unit_004B2000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range4\unit_004B2000.cpp

$(OUT)\src\PMR\range4\unit_004B2F00.obj: src\PMR\range4\unit_004B2F00.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\range4\unit_004B2F00.cpp

$(OUT)\src\PMR\range4\unit_004B3690.obj: src\PMR\range4\unit_004B3690.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\range4\unit_004B3690.cpp

$(OUT)\src\PMR\range4\unit_004B36F0.obj: src\PMR\range4\unit_004B36F0.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range4\unit_004B36F0.cpp

$(OUT)\src\PMR\range4\unit_004B5000.obj: src\PMR\range4\unit_004B5000.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\range4\unit_004B5000.cpp

$(OUT)\src\PMR\range4b\unit_004B3000b.obj: src\PMR\range4b\unit_004B3000b.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\range4b\unit_004B3000b.cpp

$(OUT)\src\PMR\revisit\revisit2_gs.obj: src\PMR\revisit\revisit2_gs.cpp
	$(CC) $(CFLAGS_OX_GS) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit2_gs.cpp

$(OUT)\src\PMR\revisit\revisit2_r1.obj: src\PMR\revisit\revisit2_r1.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit2_r1.cpp

$(OUT)\src\PMR\revisit\revisit2_r2.obj: src\PMR\revisit\revisit2_r2.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit2_r2.cpp

$(OUT)\src\PMR\revisit\revisit2_r4.obj: src\PMR\revisit\revisit2_r4.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit2_r4.cpp

$(OUT)\src\PMR\revisit\revisit3_r1.obj: src\PMR\revisit\revisit3_r1.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit3_r1.cpp

$(OUT)\src\PMR\revisit\revisit3_r4.obj: src\PMR\revisit\revisit3_r4.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit3_r4.cpp

$(OUT)\src\PMR\revisit\revisit4_r1.obj: src\PMR\revisit\revisit4_r1.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit4_r1.cpp

$(OUT)\src\PMR\revisit\revisit_r1.obj: src\PMR\revisit\revisit_r1.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit_r1.cpp

$(OUT)\src\PMR\revisit\revisit_r2.obj: src\PMR\revisit\revisit_r2.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit_r2.cpp

$(OUT)\src\PMR\revisit\revisit_r3.obj: src\PMR\revisit\revisit_r3.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit_r3.cpp

$(OUT)\src\PMR\revisit\revisit_r4.obj: src\PMR\revisit\revisit_r4.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\PMR\revisit\revisit_r4.cpp

$(OUT)\src\auto\auto_00400000.obj: src\auto\auto_00400000.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\auto\auto_00400000.cpp

$(OUT)\src\auto\auto_00420000.obj: src\auto\auto_00420000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\auto\auto_00420000.cpp

$(OUT)\src\auto\auto_00430000.obj: src\auto\auto_00430000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\auto\auto_00430000.cpp

$(OUT)\src\auto\auto_00440000.obj: src\auto\auto_00440000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\auto\auto_00440000.cpp

$(OUT)\src\auto\auto_00450000.obj: src\auto\auto_00450000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\auto\auto_00450000.cpp

$(OUT)\src\auto\auto_00460000.obj: src\auto\auto_00460000.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\auto\auto_00460000.cpp

$(OUT)\src\auto\auto_00470000.obj: src\auto\auto_00470000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\auto\auto_00470000.cpp

$(OUT)\src\auto\auto_00490000.obj: src\auto\auto_00490000.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\auto\auto_00490000.cpp

$(OUT)\src\auto\auto_004A0000.obj: src\auto\auto_004A0000.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\auto\auto_004A0000.cpp

$(OUT)\src\lib4ad\sbinet.obj: src\lib4ad\sbinet.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\lib4ad\sbinet.cpp

$(OUT)\src\lib4ad\sbinet_connection.obj: src\lib4ad\sbinet_connection.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\lib4ad\sbinet_connection.cpp

$(OUT)\src\lib4ad\sbinet_engine.obj: src\lib4ad\sbinet_engine.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\lib4ad\sbinet_engine.cpp

$(OUT)\src\lib4ad\sbinet_formatter.obj: src\lib4ad\sbinet_formatter.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\lib4ad\sbinet_formatter.cpp

$(OUT)\src\lib4ad\sbinet_library.obj: src\lib4ad\sbinet_library.cpp
	$(CC) $(CFLAGS_GF_GS) $(INCLUDES) /Fo$@ src\lib4ad\sbinet_library.cpp

$(OUT)\src\lib4ad\sbinet_lobby.obj: src\lib4ad\sbinet_lobby.cpp
	$(CC) $(CFLAGS_GS) $(INCLUDES) /Fo$@ src\lib4ad\sbinet_lobby.cpp

$(OUT)\src\lib4ad\sbinet_message.obj: src\lib4ad\sbinet_message.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\lib4ad\sbinet_message.cpp

$(OUT)\src\lib4ad\sbinet_netclass.obj: src\lib4ad\sbinet_netclass.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\lib4ad\sbinet_netclass.cpp

$(OUT)\src\lib4ad\sbinet_object.obj: src\lib4ad\sbinet_object.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\lib4ad\sbinet_object.cpp

$(OUT)\src\lib4ad\sbinet_scert.obj: src\lib4ad\sbinet_scert.cpp
	$(CC) $(CFLAGS_OX) $(INCLUDES) /Fo$@ src\lib4ad\sbinet_scert.cpp

$(OUT)\src\lib4ad\sbinet_session.obj: src\lib4ad\sbinet_session.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\lib4ad\sbinet_session.cpp

$(OUT)\src\linker\import_thunks.obj: src\linker\import_thunks.cpp
	$(CC) $(CFLAGS) $(INCLUDES) /Fo$@ src\linker\import_thunks.cpp

clean:
	@if exist $(OUT) rmdir /s /q $(OUT)
