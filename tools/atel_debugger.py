#!/usr/bin/env python3
"""Standalone ATEL Remote Debugger for Final Fantasy X PC Port.

Connects over localhost TCP to a running `ffx --atel-debug` instance (inspired
by Sony's PS2 DECI2 / ProDG ATEL debugger) to inspect ATEL workers, disassemble
bytecode with opcode and native function names, inspect/edit variables and
registers, manage breakpoints, pause/step/continue, stream traces, and jump
events live.

Zero third-party dependencies (Python 3 standard library only).
"""

import argparse
import json
import os
import queue
import shlex
import socket
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from atel_decompiler import KNOWN_EVENTS, KNOWN_SYMBOLS, decompile_instructions

try:
    import readline  # type: ignore
except ImportError:
    readline = None

# ATEL bytecode opcodes (low 7 bits; bit 7 indicates a 16-bit LE operand).
# Derived directly from src/game/atel/atel_13CA80.c.
ATEL_OPCODES = {
    0x00: "NOP",
    0x01: "LOR",
    0x02: "LAND",
    0x03: "OR",
    0x04: "XOR",
    0x05: "AND",
    0x06: "EQ",
    0x07: "NE",
    0x08: "GTU",
    0x09: "LSU",
    0x0A: "GT",
    0x0B: "LS",
    0x0C: "GEU",
    0x0D: "LEU",
    0x0E: "GE",
    0x0F: "LE",
    0x10: "BIT",
    0x11: "NBIT",
    0x12: "SHL",
    0x13: "SHR",
    0x14: "ADD",
    0x15: "SUB",
    0x16: "MUL",
    0x17: "DIV",
    0x18: "MOD",
    0x19: "NOT",
    0x1A: "NEG",
    0x1C: "BNOT",
    0x1D: "NOP1D",
    0x1E: "NOP1E",
    0x1F: "PUSHV",
    0x20: "POPV",
    0x21: "POPV_KEEP",
    0x22: "PUSHAR",
    0x23: "POPAR",
    0x24: "POPAR_KEEP",
    0x25: "POPF",
    0x26: "PUSHF",
    0x27: "PUSHREF",
    0x28: "PUSH_R0",
    0x29: "PUSH_R1",
    0x2A: "POP_R0",
    0x2B: "DUP",
    0x2C: "POP_R1",
    0x2D: "PUSHII",
    0x2E: "PUSHI",
    0x2F: "PUSHIF",
    0x30: "JMP",
    0x31: "JNZ",
    0x32: "JZ",
    0x33: "GOSUB",
    0x34: "RET",
    0x35: "CALL",
    0x36: "REQ",
    0x37: "REQSW",
    0x38: "REQEW",
    0x39: "PREQ",
    0x3A: "PREQSW",
    0x3B: "PREQEW",
    0x3C: "END",
    0x3D: "END_RET",
    0x3E: "END_ALL",
    0x3F: "END_ALL_RET",
    0x40: "BRK",
    0x45: "REQ_45",
    0x46: "REQ_46",
    0x47: "REQ_47",
    0x48: "REQ_48",
    0x49: "REQ_49",
    0x4A: "REQSW_4A",
    0x4B: "REQSW_4B",
    0x4C: "REQSW_4C",
    0x4D: "REQSW_4D",
    0x4E: "REQSW_4E",
    0x4F: "REQEW_4F",
    0x50: "REQEW_50",
    0x51: "REQEW_51",
    0x52: "REQEW_52",
    0x53: "REQEW_53",
    0x54: "HALT_RET",
    0x55: "POP_JMP",
    0x56: "POP_JNZ",
    0x57: "POP_JZ",
    0x58: "CALLF",
    0x59: "POP_I0",
    0x5A: "POP_I1",
    0x5B: "POP_I2",
    0x5C: "POP_I3",
    0x5D: "POP_F0",
    0x5E: "POP_F1",
    0x5F: "POP_F2",
    0x60: "POP_F3",
    0x61: "POP_F4",
    0x62: "POP_F5",
    0x63: "POP_F6",
    0x64: "POP_F7",
    0x65: "POP_F8",
    0x66: "POP_F9",
    0x67: "PUSH_I0",
    0x68: "PUSH_I1",
    0x69: "PUSH_I2",
    0x6A: "PUSH_I3",
    0x6B: "PUSH_F0",
    0x6C: "PUSH_F1",
    0x6D: "PUSH_F2",
    0x6E: "PUSH_F3",
    0x6F: "PUSH_F4",
    0x70: "PUSH_F5",
    0x71: "PUSH_F6",
    0x72: "PUSH_F7",
    0x73: "PUSH_F8",
    0x74: "PUSH_F9",
    0x75: "PUSH_CONST",
    0x76: "NOP76",
    0x77: "WAIT_SIG",
    0x78: "PWAIT_SIG",
    0x79: "SET_SYSENT",
    0x7A: "LINE_SIDE",
}

# ATEL native function names extracted from include/ffx/ and src/game/.
ATEL_NATIVES = {
    0x0000:'WaitFrames', 0x0001:'SetModel', 0x0002:'AttachCamera', 0x0003:'WorkerSetType3',
    0x0004:'WorkerSetType4', 0x0005:'WorkerDetach', 0x0006:'ChrAttachModel', 0x0007:'ChrDetachModel',
    0x0008:'NoOp', 0x0009:'ChrGetHandle', 0x000A:'GetBindingType', 0x000B:'GetBindingId',
    0x000C:'SgSetPlayer', 0x000D:'GetLastEventJumpId', 0x000E:'GetLastEventJumpIndex', 0x000F:'GetNowEventJumpId',
    0x0010:'GetNowEventJumpIndex', 0x0011:'MapChange', 0x0012:'SetPosXZ', 0x0013:'SetPosXYZ',
    0x0014:'MoveTargetXZ', 0x0015:'MoveSetTarget', 0x0016:'MoveSetSpeed', 0x0017:'SetArriveRadius',
    0x0018:'MoveStart', 0x0019:'TurnStart', 0x001A:'MoveWait', 0x001B:'TurnWait',
    0x001C:'MoveSetFrames', 0x001D:'TurnSetFrames', 0x001E:'FloatDropTop', 0x001F:'GetYawToMoveTarget',
    0x0020:'GetPitchToMoveTarget', 0x0021:'MoveSetYaw', 0x0022:'TurnSetAngle', 0x0023:'SetMoveYaw',
    0x0024:'SetMovePitch', 0x0025:'PosSetYaw', 0x0026:'SetRotPitch', 0x0027:'SetRotRoll',
    0x0028:'TurnSetYaw', 0x0029:'TurnSetPitch', 0x002A:'TurnSetPitch', 0x002B:'MoveSetYawStep',
    0x002C:'MoveSetPitchStep', 0x002D:'SetArriveRadiusAll', 0x002E:'TurnSetSpeed', 0x002F:'TurnSetPitchStep',
    0x0030:'TurnSetRollStep', 0x0031:'EnableOwnUserControl', 0x0032:'DisableOwnUserControl', 0x0033:'GetWorkerId',
    0x0034:'EnableTrigger', 0x0035:'DisableTrigger', 0x0036:'WorkerStopMoveAll', 0x0037:'WorkerStopTurnAll',
    0x0038:'GetWorkerX', 0x0039:'GetWorkerY', 0x003A:'GetWorkerZ', 0x003B:'MoveSetTargetWorker',
    0x003C:'TurnToWorker', 0x003D:'CopyTurnAnglesAll', 0x003E:'CopyTurnAngles', 0x003F:'TurnGetSavedYaw',
    0x0040:'TurnGetSavedPitch', 0x0041:'TurnGetSavedRoll', 0x0042:'SetPartyIndex', 0x0043:'SetPlayer',
    0x0044:'PadHeld', 0x0045:'PadRepeat', 0x0046:'PadPressed', 0x0047:'PadMapButtons',
    0x0048:'PadHeldRaw', 0x0049:'PadRepeatRaw', 0x004A:'PadPressedRaw', 0x004B:'PadGetButtonsLow',
    0x004C:'PadIsHeld', 0x004D:'PadIsPressed', 0x004E:'PadTestMapButton', 0x004F:'PadIsRepeat',
    0x0050:'PadIsHeldRaw', 0x0051:'PadIsPressedRaw', 0x0052:'PadTestButtonBit', 0x0053:'PadIsRepeatRaw',
    0x0054:'TriggerSetLine', 0x0055:'TriggerSetRadius', 0x0056:'TriggerSetActive', 0x0057:'TriggerSetPoint',
    0x0058:'TriggerSetPointDefault', 0x0059:'TriggerSetPoint', 0x005A:'TriggerSetPointYaw', 0x005B:'SetTouchRange',
    0x005C:'TriggerSetActive2', 0x005D:'ControlEnable', 0x005E:'ControlDisable', 0x005F:'halt',
    0x0060:'SetOwnUserControl', 0x0061:'SetTalkRange', 0x0063:'SetTalkAngle', 0x0064:'MsgSetText',
    0x0065:'MsgSetPos', 0x0066:'MsgSetStyle', 0x0067:'MsgSetSizePacked', 0x0068:'MsgSetSize',
    0x0069:'MsgSetInitialCancelChoice', 0x006A:'MsgOpen', 0x006B:'MsgClose', 0x006C:'MoveSetSpeedAll',
    0x006D:'MoveSetYawStepAll', 0x006E:'MoveSetPitchStepAll', 0x006F:'TurnSetSpeedAll', 0x0070:'TurnSetPitchStepAll',
    0x0071:'TurnSetRollStepAll', 0x0072:'MoveSetFrameLimit', 0x0073:'TurnSetFrameLimit', 0x0074:'MoveSetFrameLimitAll',
    0x0075:'TurnSetFrameLimitAll', 0x0076:'GetOwnWorkerType', 0x0077:'WorkerStopMove', 0x0078:'WorkerStopTurn',
    0x0079:'Echo', 0x007A:'LineExtend', 0x007B:'MsgGetText', 0x007C:'MsgWait',
    0x007D:'MsgSelect', 0x007E:'GetCtrlTopId', 0x007F:'SetTriggerMode', 0x0080:'GetEntranceX',
    0x0081:'GetEntranceY', 0x0082:'GetEntranceZ', 0x0083:'GetEntranceYaw', 0x0084:'MsgWaitEx',
    0x0085:'SetTouchRange', 0x0086:'GetEventJumpMap', 0x0087:'GetNowEventJumpId', 0x0088:'GetLastEventJumpMapNo',
    0x0089:'GetLastEventJumpId', 0x008A:'GetMapCameraId', 0x008B:'LineGetCrossSide', 0x008C:'CtrlGetRemoveClears',
    0x008E:'SetHalfHeight', 0x008F:'MsgIsReady', 0x0090:'GetMoveYaw', 0x0091:'GetYaw',
    0x0092:'GetMoveYawOf', 0x0093:'GetWorkerYaw', 0x0094:'MoveSetAcceleration', 0x0095:'SetYaw',
    0x0096:'SetPitch', 0x0097:'MsgGetState', 0x0098:'VarSetCurLevel', 0x0099:'SetPosOnSpline',
    0x009A:'SetTargetActor', 0x009B:'TriggerSetLineVec', 0x009C:'SetPosOnSpline3', 0x009D:'MsgSetFlags',
    0x009E:'MsgSetValue', 0x009F:'MsgSetMacroValue', 0x00A0:'MsgSetMacroType', 0x00A1:'MsgWinSetColor',
    0x00A2:'MsgWinSetColorBytes', 0x00A3:'GetWorkerPos', 0x00A4:'WorkerDistance', 0x00A5:'WorkerDistanceXZ',
    0x00A6:'Random', 0x00A7:'WorkerDisable', 0x00A8:'WorkerEnable', 0x00A9:'Random16',
    0x00AA:'SetBattleStatus', 0x00AB:'MapChange', 0x00AC:'SetSaveDicValue', 0x00AD:'SetSaveDicIndex',
    0x00AE:'GetSaveDic', 0x00AF:'SetBattleSceneGroup', 0x00B0:'GetBattleSceneGroup', 0x00B1:'MoveSetArcStartSpeedY',
    0x00B2:'SgEnableTkAnti', 0x00B3:'SetTkAntiX', 0x00B4:'SetTkAntiY', 0x00B5:'SetTkAntiB',
    0x00B6:'GetTkAntiX', 0x00B7:'GetTkAntiY', 0x00B8:'GetTkAntiB', 0x00B9:'SgTkAntiEnabled',
    0x00BA:'ClearSystemEntries', 0x00BB:'SetMapFadeFrames', 0x00BC:'SetMapFadeType', 0x00BD:'SkipRequestLevels',
    0x00BE:'SetEventJumpEnable', 0x00BF:'GetEntranceAtX', 0x00C0:'GetEntranceAtY', 0x00C1:'GetEntranceAtZ',
    0x00C2:'GetEntranceAtYaw', 0x00C3:'TurnIsActive', 0x00C4:'MoveIsActive', 0x00C5:'SetTurnMotions',
    0x00C6:'GetTurnKind', 0x00C7:'GetTurnMotion', 0x00C8:'GetTurnFrames', 0x00C9:'GetEntranceAtCameraEntry',
    0x00CA:'PartyAdd', 0x00CB:'PartyRemove', 0x00CC:'PartyIsJoined', 0x00CD:'WorkerInParty',
    0x00CE:'SetMovementDelay', 0x00CF:'SetScalar', 0x00D0:'GetScalar', 0x00D1:'StopMoveAll',
    0x00D2:'StopTurnAll', 0x00D3:'StopMove', 0x00D4:'StopTurn', 0x00D5:'VoiceStandby',
    0x00D6:'VoiceStart', 0x00D7:'VoiceStop', 0x00D8:'VoiceIsPlaying', 0x00D9:'SoundWait',
    0x00DA:'GetBattleStatus', 0x00DB:'EventEffectRead', 0x00DC:'EventEffectStart', 0x00DD:'EventEffectGetStat',
    0x00DE:'EventEffectWaitEnd', 0x00DF:'SfxPlay', 0x00E0:'SndSepStop', 0x00E1:'GetBattleStatusSys',
    0x00E2:'SetBattleStatusSys', 0x00E3:'TurnSetAlternateSpeed', 0x00E4:'TurnSetAlternateSpeedAll', 0x00E5:'MsgSetSelectLocksControl',
    0x00E6:'PartyIsInSlot', 0x00E7:'PartySwapIn', 0x00E8:'PartyGetMembers', 0x00E9:'SetHyoukaMenuEnable',
    0x00EA:'GetHyoukaMenuEnable', 0x00EB:'GetSlotIndex', 0x00EC:'PartyGetSlot', 0x00ED:'GetBoundPcId',
    0x00EE:'WorkerIsUserControlled', 0x00EF:'MinimapSetOwnVisible', 0x00F0:'LineSetTable', 0x00F1:'LineGetActorSide',
    0x00F2:'MinimapSetDrawFlag', 0x00F3:'MinimapSetCorner', 0x00F4:'AngleToPoint', 0x00F5:'PitchToPoint',
    0x00F6:'WaitWorkerSignal', 0x00F7:'WaitPartySignal', 0x00F8:'DebugVarMemset', 0x00F9:'GetEventNewGame',
    0x00FA:'SetEventNewGame', 0x00FB:'MsgGetInputCursor', 0x00FC:'SetSaveEventBit', 0x00FD:'SfxPlayEx',
    0x00FE:'SndSepVolumeDirect', 0x00FF:'SndSepPanDirect', 0x0100:'SndSepVolumeTranslate', 0x0101:'SndSepPanTranslate',
    0x0102:'MusicLoad', 0x0103:'MusicClearIfTrack', 0x0104:'MusicPlay', 0x0105:'MusicWaitLoaded',
    0x0106:'Snd3dSetVar', 0x0107:'Snd3dSetActorSource', 0x0108:'Snd3dSetPos', 0x0109:'Snd3dCalc',
    0x010A:'Snd3dStop', 0x010B:'MapJump', 0x010C:'MapChangeDefault', 0x010D:'ImportantSetIndexed',
    0x010E:'GetAlbhedFlg', 0x010F:'MsgSetNumberInput', 0x0110:'MsgGetInputValue', 0x0111:'PartyPushMembers',
    0x0112:'PartyPopMembers', 0x0113:'PartyHasBackup', 0x0114:'CtrlSetByte2Bits', 0x0115:'BgSepSetWaterKickEnable',
    0x0116:'WorkerQueueOneCycle', 0x0117:'WorkerQueueCyclePropagate', 0x0118:'WorkerQueueTwoCycles', 0x0119:'ChrGetEquipModel',
    0x011A:'LoadEventTexList', 0x011B:'SpriteShow', 0x011C:'SpriteHide', 0x011D:'SpriteSetAlpha',
    0x011E:'SpriteSetBrightness', 0x011F:'SpriteSetPos', 0x0120:'SpriteSetScale', 0x0121:'PadGetBindFlag',
    0x0122:'PadGetAnalog', 0x0123:'Echo', 0x0124:'Echo', 0x0125:'SetPosXZ',
    0x0126:'SetPos', 0x0127:'WorkerInTouchRange', 0x0128:'WorkerInRadius', 0x0129:'SpriteSetColor',
    0x012A:'SpriteSetFlag', 0x012B:'SetInteractLoveParamEnable', 0x012C:'SetInteractLoveParamGain', 0x012D:'GetLoveParam',
    0x012E:'AddLoveParam', 0x012F:'SubLoveParam', 0x0130:'SetLoveParam', 0x0131:'ClearEventFlag',
    0x0132:'WorkerTriggerSetActive', 0x0133:'WorkerTriggerSetActive', 0x0134:'ChrLoadAlias', 0x0135:'GetGil',
    0x0136:'GiveGil', 0x0137:'PayGil', 0x0138:'SetGil', 0x0139:'MsgNumberInput',
    0x013A:'MsgNumberInputEx', 0x013B:'MsgChoice', 0x013C:'MsgChoiceEx', 0x013D:'SndTransSepGroup',
    0x013E:'WorkerSetRunInBattleEnd', 0x013F:'MacroDicText', 0x0140:'MsgBuildChoiceText', 0x0141:'MsgSetTextVar',
    0x0142:'BitIndex', 0x0143:'BgSepFadeOut', 0x0144:'BgSepFadeIn', 0x0145:'MinimapSetPos',
    0x0146:'MinimapSetSize', 0x0147:'MinimapSetOwnMarker', 0x0148:'MinimapSetMarker', 0x0149:'MinimapSetCtrlTopMarker',
    0x014A:'SetBattleEndStatus', 0x014B:'SndSetFoot3d', 0x014C:'SndSetFoot3dSlot', 0x014D:'GetMaxLoveParamIndex',
    0x014E:'GetAngleFromCenter', 0x014F:'AngleDiffWithin', 0x0150:'SndFoot3dOn', 0x0151:'FootstepHookEnable',
    0x0152:'SndFoot3dOff', 0x0153:'SndFoot3dOffSlot', 0x0154:'SndFootOn', 0x0155:'SndFootOnSlot',
    0x0156:'SndFootOff', 0x0157:'SndFootOffSlot', 0x0158:'PartySlotSet', 0x0159:'PartySlotSetOf',
    0x015A:'MsgSetTextRaw', 0x015B:'GiveEventReward', 0x015C:'SetFootKickStay', 0x015D:'MinimapSetBlizFlag',
    0x015E:'MinimapSetForceDraw', 0x015F:'ImportantSet', 0x0160:'ImportantGet', 0x0161:'ImportantReset',
    0x0162:'SndKinuOn', 0x0163:'SndKinuOnSlot', 0x0164:'SndKinuOff', 0x0165:'SndKinuOffSlot',
    0x0166:'MusicStart', 0x0167:'MusicSetReplayPoint', 0x0168:'MusicPlayFast', 0x0169:'MusicSetMute',
    0x016A:'MusicVolumeDirect', 0x016B:'MusicVolumeTranslate', 0x016C:'MusicStopCurrent', 0x016D:'MusicStop',
    0x016E:'SetMapMarkerPos', 0x016F:'BackupEventJump', 0x0170:'BackupEventJump', 0x0171:'CharRestoreHp',
    0x0172:'CharRestoreMp', 0x0173:'GetMovePitch', 0x0174:'GetRotPitch', 0x0175:'GetMovePitchOf',
    0x0176:'GetRotPitchOf', 0x0177:'WorkerSetRunInBattle', 0x0178:'GetEffectFlag', 0x0179:'WaitEffectFlag',
    0x017A:'SetEffectFlag', 0x017B:'ClearEffectFlag', 0x017C:'MusicMultiStart', 0x017D:'MusicMultiStart',
    0x017E:'MusicCrossStart', 0x017F:'CurMusicVolumeDirect', 0x0180:'CurMusicVolumeTranslate', 0x0181:'GetRotRoll',
    0x0182:'GetRotRollOf', 0x0183:'StopTurnSetRotRoll', 0x0184:'MusicTempoDirect', 0x0185:'MusicTempoTranslate',
    0x0186:'MusicPitchDirect', 0x0187:'MusicPitchTranslate', 0x0188:'MusicFadeOut', 0x0189:'SetMapIdPage',
    0x018A:'SetEffectFlags2Bit', 0x018B:'ClearEffectFlags2Bit', 0x018C:'SfxPitchDirect', 0x018D:'SfxPitchTranslate',
    0x018E:'VoiceVolumeDirect', 0x018F:'VoiceVolumeTranslate', 0x0190:'VoicePanDirect', 0x0191:'VoicePanTranslate',
    0x0192:'SetInteractionRadiusBonus', 0x0193:'SndTrackRequest', 0x0194:'SetAlternatePortrait', 0x0195:'WaitEffectStateZero',
    0x0196:'FpBindAttached', 0x0197:'WorkerAttachDobj', 0x0198:'AttachAnimDobj', 0x0199:'AttachAnimOwnDobj',
    0x019A:'AttachChrDobj', 0x019B:'AttachChrOwnDobj', 0x019C:'GetSubTitleIfVoiceOn', 0x019D:'BindOff',
    0x019E:'IsCtrl0Running', 0x019F:'IsCtrlRunning', 0x01A0:'SndSepPlay', 0x01A1:'DobjSetMimeParam',
    0x01A2:'DobjSetMimeParam3', 0x01A3:'DobjSetMimeParam2', 0x01A4:'DobjSetMimeParam1', 0x01A5:'TexSwapSetFrame',
    0x01A6:'PartyFillSlots', 0x01A7:'BtlGet', 0x01A8:'GetChrKills', 0x01A9:'GetChrBattles',
    0x01AA:'GetChrKnockouts', 0x01AB:'GetBattleCount', 0x01AC:'GetMonsterCapture', 0x01AD:'AddMonsterCapture',
    0x01AE:'RemoveMonsterCapture', 0x01AF:'AddMonsterCaptureN', 0x01B0:'MovieSetTexture', 0x01B1:'MovieRelease',
    0x01B2:'GetItemCount', 0x01B4:'IsShoutVoiceRead', 0x01B5:'TextureVideoPlay', 0x01B6:'EquipHasUnmarked',
    0x01B7:'ChangeWeaponWakka', 0x01B8:'EquipMarkFirst', 0x01B9:'EquipUnmarkFirst', 0x01BA:'ChrGetEquipModel',
    0x01BB:'GetMusicPlayState', 0x01BC:'SetForcePlaceId', 0x01BD:'SetWaterBattleEffect', 0x01BE:'GetWaterBattleEffect',
    0x01BF:'SetNotAuronPatchFlag', 0x01C0:'SetEffectParam', 0x01C1:'MovieStopKeepBuffers', 0x01C2:'MovieLoad',
    0x01C3:'SetBattleEnd', 0x01C4:'SetDispatchBattleEndSignals', 0x01C5:'AlBhedDictionary', 0x01C6:'TakeFirstCallFlag',
    0x01C7:'GetCdSizeKb', 0x01C8:'DisposeAnimOwnDobj', 0x01C9:'DisposeAnimDobj', 0x01CA:'SetOwnKeepBattlePos',
    0x01CB:'SetKeepBattlePos', 0x01CC:'GetNowPlayMusic', 0x01CD:'GetMusicNumber', 0x01CE:'BindEffDrawOn',
    0x01CF:'BindEffDrawOff', 0x01D0:'SetOwnKeepBattleMotion', 0x01D1:'WaitFrames', 0x01D2:'MsgTextMatchesSave',
    0x01D3:'SetReverbPlaySwitch', 0x01D4:'ChrSetEnClip', 0x01D5:'CdQueueModuleRead', 0x01D6:'VoiceGetStreamPos',
    0x01D7:'CdQueueSector', 0x01D8:'VibrateStartLevel', 0x01D9:'SetChr6Name', 0x01DA:'VibrateStartLevel3',
    0x01DB:'VibrateStop', 0x01DC:'VibrateStop3', 0x01DD:'VibrateWait3Arg', 0x01DE:'VibrateWait3',
    0x01DF:'SetKeepBattleMotion', 0x01E0:'ChrSetEffectLevel', 0x01E1:'ChrGetEffectLevel', 0x01E2:'EnableHamonEffect',
    0x01E3:'DisableHamonEffect', 0x01E4:'SetHamonWave', 0x01E5:'SetHamonColor', 0x01E6:'SetHamonFadeLine',
    0x01E7:'MusicPhraseStart', 0x01E8:'SepClear', 0x01E9:'MsgCloseWait', 0x01EA:'VibrateSetStreamExt',
    0x01EB:'VibrateSetStreamCommon', 0x01EC:'VibrateSetStream', 0x01ED:'DebugHang', 0x01EE:'VibrateStop1',
    0x01EF:'VibrateStop2', 0x01F0:'SetHalfTurnAngle', 0x01F1:'GetHalfTurnAngle', 0x01F2:'GetSummonJoinMask',
    0x01F3:'SummonChoiceText', 0x01F4:'MaskNthBitHigh', 0x01F5:'MenuSetDummyControlerFlag', 0x01F6:'SetDummyCtrlPending',
    0x01F7:'BtlEndMovieFadeout', 0x01F8:'MusicFadeOutTrack', 0x01F9:'PartyRemoveClearBit4', 0x01FA:'GetMenuHelpExtArg',
    0x01FB:'GetMenuHelpExtMode', 0x01FC:'LearnCommand', 0x01FD:'ForgetCommand', 0x01FE:'GetSaveCommand',
    0x01FF:'FootSoundOn', 0x0200:'FootSoundOnChr', 0x0201:'FootSoundOff', 0x0202:'FootSoundOffChr',
    0x0203:'ChrLoadModel', 0x0204:'SetInteractionHalfHeight', 0x0205:'BindEffWalkOn', 0x0206:'BindEffWalkOff',
    0x0207:'BindEffBreathOn', 0x0208:'BindEffBreathOff', 0x0209:'BindEffWaterOn', 0x020A:'BindEffWaterOff',
    0x020B:'SetOwnKeepBattlePosParty', 0x020C:'SetKeepBattlePosParty', 0x020D:'SetSphereMonitor', 0x020E:'GetSphereMonitor',
    0x020F:'SetForceBattleMap', 0x0210:'SetHelpEventFlag', 0x0211:'ClearHelpEventFlag', 0x0212:'SetCameraWaterLevel',
    0x0213:'ChrGetAttachBone', 0x0214:'ChrGetOptposElem', 0x0215:'SetLegendAbility', 0x0216:'LearnCommandMsg',
    0x0217:'BtlGetInit', 0x0218:'GetMonsterCapture', 0x0219:'AddMonsterCaptureN', 0x021A:'CheckCaptMonster',
    0x021B:'CheckCaptMonster', 0x021C:'CheckCaptMonster', 0x021D:'PrimerHandOut', 0x021E:'InitHamonParam',
    0x021F:'EnableLoveParam', 0x0220:'DisableLoveParam', 0x0223:'SetVibrateConfig', 0x0224:'GetVibrateConfig',
    0x0225:'ShopSetRatio', 0x0226:'FpSetDisp', 0x0227:'SetDispatchBattleEndSignals', 0x0228:'TurnTargetDistance',
    0x0229:'SetBattleEndElem0Off', 0x022A:'SetBattleEndElem1Off', 0x022B:'WaitAbilityMapStart', 0x022C:'MenuSetDummyAnalogControler',
    0x022D:'WaitPadButton', 0x022E:'SetMcfpInWater', 0x022F:'ChrSetVu1Clipmode', 0x0230:'SetOwnKeepBattleResHide',
    0x0231:'SetKeepBattleResHide', 0x0232:'PulseDummyCtrlPending', 0x0233:'SetMainFrameRatio', 0x0234:'FlushAlbhedDic',
    0x0235:'GetAlbhedDicBits', 0x0236:'MsgGetText', 0x0237:'BuildChoiceText', 0x0238:'GetEventFlag',
    0x0239:'SetEventFlag', 0x023A:'SetDolby', 0x023B:'GetHelpEventFlag', 0x023C:'AllHelpEventFlags',
    0x023D:'SetStartGame', 0x023E:'SepLock', 0x023F:'SetShapeEnable', 0x0240:'SetWeaponInvisible',
    0x0241:'SetPauseEnable', 0x0242:'GetHddStatus', 0x0243:'GetHddInstallError', 0x0244:'ChrFieldModeUpdate',
    0x0245:'EtBindDefaultSetBit11', 0x0246:'EtBindDefaultClearBit13', 0x0247:'EtBindDefaultSetBit13', 0x0248:'EtBindDefaultClearBit12',
    0x0249:'EtBindDefaultSetBit12', 0x024A:'SetHddConfig', 0x024B:'ChrSetHideEvent', 0x024C:'ForceDisableHide',
    0x024D:'SetSoftResetEnable', 0x024E:'SetVoiceWait', 0x024F:'PadRepeat2', 0x0250:'PadRepeat2Raw',
    0x0251:'PadIsRepeat2', 0x0252:'PadIsRepeat2Raw', 0x0253:'GetLang', 0x0254:'SaveMenuSetBits1415',
    0x0255:'SaveMenuGetBits1415', 0x0256:'MsgWinSetFlag28', 0x0257:'MsgWinClearField28', 0x0258:'SetEnglishMode',
    0x0259:'SetScale', 0x025A:'GetAsiaMode', 0x1000:'CtrlSetSlotEntry', 0x1001:'Sin',
    0x1002:'Cos', 0x1003:'Tan', 0x1004:'Atan', 0x1005:'Atan2',
    0x1006:'Sqrt', 0x1007:'Rsqrt', 0x1008:'SinTable', 0x1009:'CosTable',
    0x100A:'Echo', 0x100B:'ShiftLeft15', 0x100C:'FloatToFixed15', 0x100D:'AngleTo15Bits',
    0x100E:'AngleTo12Bits', 0x100F:'AngleFrom15Bits', 0x1010:'AngleFrom12Bits', 0x1011:'Atan2XZ',
    0x1012:'YawPitchTo', 0x1013:'WrapAngle', 0x1014:'AngleStep', 0x1015:'FacingWithin',
    0x1016:'InRadius', 0x1017:'CalcSpline', 0x1018:'PolarToVector', 0x1019:'Fabs',
    0x101A:'DistanceXZ', 0x101B:'Distance3D', 0x101C:'SetVarSlot', 0x101D:'SetVarSlot',
    0x4000:'Empty', 0x4001:'SetSuimen', 0x4003:'Flash', 0x4004:'FadeIn',
    0x4005:'FadeOut', 0x4006:'FadeInWhite', 0x4007:'FadeOutWhite', 0x4008:'FilterAdd',
    0x4009:'FilterSub', 0x400A:'MotionBlur', 0x400B:'FadeReset', 0x400C:'FilterReset',
    0x400D:'FadeWait', 0x400E:'EnableCalcMap', 0x400F:'EnableDrawMap', 0x4010:'DropArgs',
    0x4011:'LightSetDir', 0x4012:'LightSetColor', 0x4013:'LightSet', 0x4014:'EnFocus',
    0x4015:'SetFocus', 0x4016:'PlayerSetSpeed', 0x4017:'IdSetMapTable', 0x4018:'IdGetMapTable',
    0x4019:'AccRequestCurrent', 0x401A:'AccSetAlpha', 0x401B:'AccSetDrawMap', 0x401C:'AccEnableBG',
    0x401D:'MenuOpen', 0x401E:'SgTest', 0x401F:'CacheClear', 0x4020:'CacheClearFast',
    0x4021:'CacheDisposeChr', 0x4022:'SetKeepFps', 0x4023:'PLightAllocate', 0x4024:'PLightDispose',
    0x4025:'PLightDefine', 0x4026:'PLightSetPos', 0x4027:'PLightGetPos', 0x4028:'PLightSetColor',
    0x4029:'PLightGetColor', 0x402A:'PLightSetEnable', 0x402B:'PLightGetEnable', 0x402C:'PLightSetRadius',
    0x402D:'PLightGetRadius', 0x402E:'PLightSetLight', 0x402F:'PLightGetLight', 0x4030:'SetCameraFollow',
    0x4031:'GetCameraFollow', 0x4032:'PLightSetAttenuation', 0x4033:'PLightGetAttenuation', 0x4034:'SetMapAlphaFast',
    0x4035:'GetMapAlphaDropped', 0x4036:'GlobalSetWind', 0x4037:'GlobalGetWind', 0x4038:'MemDump',
    0x4039:'AccSetClear', 0x403A:'AccSetDrawChr', 0x403B:'FootSetMaterial', 0x403C:'SetWaterLimit',
    0x403D:'SgMemSetFast', 0x403E:'PlayerSetDirFix', 0x403F:'CameraGetYaw', 0x4040:'SetControlAngle',
    0x4041:'Empty', 0x4042:'Empty', 0x4043:'SetShadowDir', 0x4044:'DropThree',
    0x4045:'PlayerSetDiving', 0x4046:'SetShadowSemi', 0x5000:'ChrSetSequence', 0x5001:'ChrLoadMotionGroup',
    0x5002:'ChrSetSequence', 0x5003:'ChrWaitMotion', 0x5004:'ChrMotionActive', 0x5005:'ChrReleaseMotion',
    0x5006:'ChrSetScaleAll', 0x5007:'ChrSetScale', 0x5008:'ChrHide', 0x5009:'ChrSetPushWeight',
    0x500A:'ChrSetHiju', 0x500B:'ChrSetGroundHeight', 0x500C:'DropArg', 0x500D:'ChrSetHideEvent',
    0x500E:'ChrSetGroundFollow', 0x500F:'ChrSetBodyHit', 0x5010:'ChrLoadSystemMgrp', 0x5011:'ChrDisposeSystemMgrp',
    0x5013:'ChrSetFieldMode', 0x5014:'ChrSetShade', 0x5015:'ChrSetShadeColor', 0x5016:'ChrSetOffset',
    0x5017:'chSetGravMode', 0x5018:'ChrSetMotionSpeed', 0x5019:'ChrPlayMotionMarks', 0x501A:'ChrPlayMotion',
    0x501B:'ChrSetSequence', 0x501D:'ChrSetSequence', 0x501E:'ChrWaitMotion', 0x501F:'ChrMotionActive',
    0x5020:'ChrReleaseMotion2', 0x5021:'ChrSetMotionSpeed', 0x5022:'ChrSetMotionSeqLevel', 0x5023:'NoOp',
    0x5024:'NoOp', 0x5025:'ChrSetAutoMotion', 0x5026:'ChrGetElemPos', 0x5027:'ChrElemPosOffset',
    0x5028:'ChrSetChgRun', 0x5029:'ChrSetShadowMode', 0x502A:'ChrSetDistanceCull', 0x502B:'NoOp',
    0x502C:'ChrAttachDirect', 0x502D:'ChrAttach', 0x502E:'ChrGetMapId', 0x502F:'ChrMapIdOf',
    0x5030:'ChrGetSoundId', 0x5031:'ChrSoundIdOf', 0x5032:'ChrPlayDefaultMotion', 0x5033:'ChrFadeAlpha',
    0x5034:'ChrSetMotionBlend', 0x5035:'ChrGetSeqFrame', 0x5036:'ChrGetOptPos', 0x5037:'ChrGetOptPos0',
    0x5038:'ChrCamRefPos', 0x5039:'ChrSetHitRadiusScale', 0x503A:'ChrSetClipZ', 0x503B:'ChrDisposeSystemMgrp',
    0x503C:'ChrDisposeMgrp', 0x503D:'ChrDisposeData', 0x503E:'ChrDisposeData', 0x503F:'ChrSetSequence',
    0x5040:'ChrSetSequence', 0x5041:'ChrPlayMotionMarks', 0x5042:'ChrPlayMotion2', 0x5043:'ChrPlayMarksOf',
    0x5044:'ChrPlayMotionOf', 0x5045:'ChrPlayMarksOf', 0x5046:'ChrPlayMotionOf', 0x5047:'ChrSetSequenceOf',
    0x5048:'ChrSetSequenceOf', 0x5049:'ChrWaitMotionOf', 0x504A:'ChrMotionActiveOf', 0x504B:'ChrResetMotionOf',
    0x504C:'ChrMotionSpeedOf', 0x504D:'ChrAllSetThickness', 0x504E:'ChrLoad', 0x504F:'ChrDataReadSync',
    0x5050:'ChrSetMotionSeqLevelOf', 0x5051:'ChrGetMotionFrame', 0x5052:'ChrAttachDirectOffset', 0x5053:'ChrGetElemDirect',
    0x5054:'ChrSetPartHide', 0x5055:'ChrGetPartHide', 0x5056:'ChrSetBoneUpdate', 0x5057:'ChrSetBoneUpdate',
    0x5058:'ChrAllBoneUpdate', 0x5059:'ChrSetSysMotion', 0x505A:'ChrSetClutBase', 0x505B:'ChrSetImageBase',
    0x505C:'ChrSetNextMotionBlend', 0x505D:'ChrGetMotion', 0x505E:'ChrGetSpeed', 0x505F:'ChrSetMotionLoop',
    0x5060:'ChrEnableShade', 0x5061:'ChrReadMgrp', 0x5062:'ChrSyncSystemMgrp', 0x5063:'ChrSyncSystemMgrp',
    0x5064:'ChrDataReadSync', 0x5065:'ChrReadEventMgrp', 0x5066:'ChrSyncEventMgrp', 0x5067:'ChrSetDrawCull',
    0x5068:'WaitCdIdle', 0x5069:'ChrSetKeepFps', 0x506A:'ChrSetPlightEnable', 0x506B:'ChrGetPlightEnable',
    0x506C:'ChrSetPlightMask', 0x506D:'ChrSetRotX', 0x506E:'ChrSetBindScale', 0x506F:'ChrSetHideCalc',
    0x5070:'ChrGetHideCalc', 0x5071:'ChrLoadTextureImage', 0x5072:'ChrGetPNum', 0x5073:'ChrSetOverlapHit',
    0x5074:'ChrGetOverlapHit', 0x5075:'ChrGetMotionFrameOf', 0x5076:'ChrSetAutoTalk', 0x5077:'ChrGetAutoTalk',
    0x5078:'ChrSetTextureAnim', 0x5079:'ChrSetNeckEnable', 0x507A:'ChrSetNeckTarget', 0x507B:'ChrNeckTargetPos',
    0x507C:'ChrNeckTargetCam', 0x507D:'ChrSetNeckRot', 0x507E:'ChrSetAutoTalkOf', 0x507F:'ChrSetModelAlpha',
    0x5080:'ChrSetHitHeight', 0x5081:'ChrSetChocobo', 0x5082:'ChrSetClothEnable', 0x5083:'ChrSetClipMode',
    0x5084:'ChrSetNeckSpeed', 0x5085:'ChrSetShadowHeight', 0x5086:'ChrRequestBoneUpdate', 0x5087:'ChrRefreshAllBones',
    0x5088:'ChrSetShadeId', 0x5089:'ChrPlayMotionIncl', 0x508A:'ChrPlayInclOf', 0x508B:'ChrPlayMotionIncl',
    0x508C:'ChrPlayInclOf', 0x508D:'ChrTexAnimTimer', 0x508E:'ChrSetClothGravity', 0x6000:'camSleep',
    0x6001:'camWakeUp', 0x6002:'camSetPos', 0x6003:'camGetPos', 0x6004:'camSetPolar',
    0x6005:'camSetPolarOffset', 0x6006:'camSetHypot', 0x6007:'camSetHypot2', 0x6008:'camSetHypot3',
    0x6009:'camSetAct', 0x600A:'camSetFilter', 0x600B:'camSetFilter2', 0x600C:'camSetFilterY',
    0x600D:'camSetFilterY2', 0x600E:'camSleepFilter', 0x600F:'camResetFilter', 0x6010:'camMove',
    0x6011:'camMovePolar', 0x6012:'camMoveCos', 0x6013:'camMovePolarCos', 0x6014:'camMoveAcc',
    0x6015:'camMovePolarAcc', 0x6016:'camResetMove', 0x6017:'camSetInertia', 0x6018:'camSetDirVector',
    0x6019:'camResetDirVector', 0x601A:'camWait', 0x601B:'camCheck', 0x601C:'camSetDataPoint',
    0x601D:'camSetDataPointHypot', 0x601E:'camSetDataPoint2', 0x601F:'camSetDataPointHypot2', 0x6020:'refSetPos',
    0x6021:'refGetPos', 0x6022:'refSetPolar', 0x6023:'refSetPolarOffset', 0x6024:'refSetHypot',
    0x6025:'refSetHypot2', 0x6026:'refSetHypot3', 0x6027:'refSetAct', 0x6028:'refSetFilter',
    0x6029:'refSetFilter2', 0x602A:'refSetFilterY', 0x602B:'refSetFilterY2', 0x602C:'refSleepFilter',
    0x602D:'refResetFilter', 0x602E:'refMove', 0x602F:'refMovePolar', 0x6030:'refMoveCos',
    0x6031:'refMovePolarCos', 0x6032:'refMoveAcc', 0x6033:'refMovePolarAcc', 0x6034:'refResetMove',
    0x6035:'refSetInertia', 0x6036:'refSetDirVector', 0x6037:'refResetDirVector', 0x6038:'refWait',
    0x6039:'refCheck', 0x603A:'camSetRoll', 0x603B:'camSetScrDpt', 0x603C:'camSetAct2',
    0x603D:'refSetAct2', 0x603E:'camSetBtl', 0x603F:'refSetBtl', 0x6040:'camSetBtlPolar',
    0x6041:'refSetBtlPolar', 0x6042:'refMoveStat', 0x6043:'camMoveStat', 0x6044:'camSetBtlPolar2',
    0x6045:'refSetBtlPolar2', 0x6046:'camSetSpline', 0x6047:'refSetSpline', 0x6048:'camStartSpline',
    0x6049:'camRegSpline', 0x604A:'refStartSpline', 0x604B:'refRegSpline', 0x604C:'camSetChrPolar',
    0x604D:'camSetChrPolar2', 0x604E:'camScrSet', 0x604F:'camScrOff', 0x6050:'camDrawSet',
    0x6051:'camDrawLink', 0x6052:'camScrLink', 0x6053:'camScrMove', 0x6054:'camScrMoveCos',
    0x6055:'camScrMoveAcc', 0x6056:'camDrawMove', 0x6057:'camDrawMoveCos', 0x6058:'camDrawMoveAcc',
    0x6059:'refSetSplineFilter', 0x605A:'refSetSplineFilter2', 0x605B:'camSetSpline2', 0x605C:'refSetShake',
    0x605D:'camSetShake', 0x605E:'camSetScreenShake', 0x605F:'refResetShake', 0x6060:'camResetShake',
    0x6061:'camResetScreenShake', 0x6062:'refWaitShake', 0x6063:'camWaitShake', 0x6064:'camWaitScreenShake',
    0x6065:'camPriority', 0x6066:'refSetShakeB', 0x6067:'camSetShakeB', 0x6068:'camSetScreenShakeB',
    0x6069:'refSetShake2', 0x606A:'camSetShake2', 0x606B:'camSetScreenShake2', 0x606C:'refSetShake2B',
    0x606D:'camSetShake2B', 0x606E:'camSetScreenShake2B', 0x606F:'refSetShake3', 0x6070:'camSetShake3',
    0x6071:'camSetScreenShake3', 0x6072:'refSetShake3B', 0x6073:'camSetShake3B', 0x6074:'camSetScreenShake3B',
    0x6075:'camScrSetCam', 0x6076:'camFreeBattle', 0x6077:'camGetRoll_ResultF', 0x6078:'camGetScrDpt',
    0x6079:'camScrResetMove', 0x607A:'camDrawResetMove', 0x607B:'camScrWait', 0x607C:'camDrawWait',
    0x607D:'camBlur', 0x607E:'camFocus', 0x607F:'camSetFocus', 0x6080:'camRand',
    0x6081:'refSetShake4', 0x6082:'camSetShake4', 0x6083:'refSetShake5', 0x6084:'camSetShake5',
    0x6085:'camGetRealPos', 0x6086:'refGetRealPos', 0x6087:'refReset', 0x6088:'camReset',
    0x6089:'ScreenShakeKind9', 0x7000:'btlTerminateAction', 0x7001:'btlSetRandPosFlag', 0x7002:'btlExe',
    0x7003:'btlDirTarget', 0x7004:'btlSetDirRate', 0x7005:'btlGetWater', 0x7006:'btlDirBasic',
    0x7007:'btlSetMotion', 0x7008:'btlWaitMotion', 0x7009:'ChrSetGravMode', 0x700A:'btlSetHeight',
    0x700B:'btlSetDirectCommand', 0x700C:'btlMove', 0x700D:'btlDirPos', 0x700E:'btlSetDamage',
    0x700F:'GetActorProperty', 0x7010:'btlSearchChr', 0x7011:'btlCameraMode', 0x7012:'btlTerminateEffect',
    0x7013:'btlChrSp', 0x7014:'btlGetComNum', 0x7015:'btlPrint', 0x7016:'btlTerminateMotion',
    0x7017:'btlSetNormalEffect', 0x7018:'SetActorsProperty', 0x7019:'btlGetReCom', 0x701A:'GetComInfo',
    0x701B:'btlChangeReCom', 0x701C:'btlSetMotionLevel', 0x701D:'btlGetMotionLevel', 0x701E:'btlCountChr',
    0x701F:'btlChgWaitMotion', 0x7020:'btlCheckStartEffect', 0x7021:'btlGetChrNum', 0x7022:'btlSetFirstAttack',
    0x7023:'btlDistTarget', 0x7024:'btlGetBtlScene', 0x7025:'btlSearchChr2', 0x7026:'btlSetWeak',
    0x7027:'btlGetWeak', 0x7028:'btlSetScale', 0x7029:'btlSetFlying', 0x702A:'btlCheckBtlPos',
    0x702B:'btlCheckMotion', 0x702C:'btlSetHoming', 0x702D:'btlResetMove', 0x702E:'btlMoveTargetDist',
    0x702F:'btlOut', 0x7030:'btlGetMoveFlag', 0x7031:'btlStartMotion', 0x7032:'btlSetChrBtlDir',
    0x7033:'btlSetEnMapID', 0x7034:'btlComplete', 0x7035:'btlGetCompInfo', 0x7036:'btlSetTrans',
    0x7037:'btlAddCom', 0x7038:'btlDelCom', 0x7039:'btlTerminateDeath', 0x703A:'btlSetSpeed',
    0x703B:'btlSetCommandUse', 0x703C:'btlOff', 0x703D:'btlOn', 0x703E:'btlWait',
    0x703F:'camReq', 0x7040:'btlMagicStart', 0x7041:'btlMagicEnd', 0x7042:'btlMes',
    0x7043:'btlMesWait', 0x7044:'btlMesClose', 0x7045:'btlDistTargetFrame', 0x7046:'btlSplineStart',
    0x7047:'btlSplineRegist', 0x7048:'btlSplineRegistPos', 0x7049:'btlSplineMove', 0x704A:'btlCheckMove',
    0x704B:'btlReqMotion', 0x704C:'btlWaitReqMotion', 0x704D:'btlSetDeathLevel', 0x704E:'btlSetDeathPattern',
    0x704F:'btlSetEventChrFlag', 0x7050:'btlResetParam', 0x7051:'btlWaitNormalEffect', 0x7052:'btlChrLink',
    0x7053:'btlMoveJump', 0x7054:'btlSetChrPosElem', 0x7055:'btlSetBodyHit', 0x7056:'btlSetSpecialBattle',
    0x7057:'btlDirMove', 0x7058:'btlCheckMotionNum', 0x7059:'btlMoveTargetDist2D', 0x705A:'btlSetAbsCommand',
    0x705B:'btlGetCamWidth', 0x705C:'btlGetCamHeight', 0x705D:'btlSetBindEffect', 0x705E:'btlResetBindEffect',
    0x705F:'btlPrintF', 0x7060:'btlSetStatEff', 0x7061:'btlClearStatEff', 0x7062:'btlSetHitEffect',
    0x7063:'btlWaitHitEffect', 0x7064:'btlVoiceStandby', 0x7065:'btlVoiceStart', 0x7066:'btlVoiceStop',
    0x7067:'btlGetVoiceStatus', 0x7068:'btlVoiceSync', 0x7069:'btlSearchChrCamera', 0x706A:'btlCheckTargetOwn',
    0x706B:'btlSetModelHide', 0x706C:'btlSoundEffectNormal', 0x706D:'btlSoundStreamNormal', 0x706E:'btlReqVoice',
    0x706F:'btlSetMotion2', 0x7070:'btlStatusOn', 0x7071:'btlStatusOff', 0x7072:'btlmes2',
    0x7073:'btlAttachWeapon', 0x7074:'btlDetachWeapon', 0x7075:'btlReqWeaponMotion', 0x7076:'btlBallSplineMove',
    0x7077:'btlDistTargetFrameBall', 0x7078:'ChrGetComInfo', 0x7079:'btlResetWeapon', 0x707A:'btlGetCalcResult',
    0x707B:'btlSoundEffect', 0x707C:'btlWaitSound', 0x707D:'btlSetDebug', 0x707E:'btlGetDebug',
    0x707F:'btlSetBtlPos', 0x7080:'btlChangeAuron', 0x7081:'btlWaitExe', 0x7082:'btlSetFreeEffect',
    0x7083:'btlSetAfterImage', 0x7084:'btlResetAfterImage', 0x7085:'btlMoveAttack', 0x7086:'btlUseChrMpLimit',
    0x7087:'btlSoundEffectFade', 0x7088:'btlRegSoundEffect', 0x7089:'btlRegSoundEffectFade', 0x708A:'btlInitEncount',
    0x708B:'btlGetEncount', 0x708C:'btlSetEncount', 0x708D:'btlGetLastActionChr', 0x708E:'btlCheckBtlPos2',
    0x708F:'btlDirPosBasic', 0x7090:'btlSetCriticalEffect', 0x7091:'btlChangeChrName', 0x7092:'btlGetGroundDist',
    0x7093:'btlCheckDirFlag', 0x7094:'btlSetTransVisible', 0x7095:'btlGetMoveFrameRest', 0x7096:'btlGetReflect',
    0x7097:'btlOff2', 0x7098:'btlCheckDefenseMotion', 0x7099:'btlSetCursorType', 0x709A:'btlCheckPoison',
    0x709B:'btlGetChrPosY', 0x709C:'btlGetTargetDir', 0x709D:'btlWaitMotion_avoid', 0x709E:'btlSetMotionSignal',
    0x709F:'btlGetChrTargetDir', 0x70A0:'btlSetUpVectorFlag', 0x70A1:'btlGetChrNum2', 0x70A2:'btlMotionRead',
    0x70A3:'btlSetMotionAbs', 0x70A4:'btlMotionDispose', 0x70A5:'btlSetMapCenter', 0x70A6:'btlSetEscape',
    0x70A7:'btlGetMotionData', 0x70A8:'ChrSetMotionInfo', 0x70A9:'btlmeswait_voice', 0x70AA:'GetSelfProperty',
    0x70AC:'ChrGetMotionInfo', 0x70AD:'btlCheckWakkaWeapon', 0x70AE:'btlGetLastDeathChr', 0x70AF:'btlGetVoiceFlag',
    0x70B0:'btlDistTargetFrame2', 0x70B1:'btlPrintSp', 0x70B2:'SetSelfFloatProperty', 0x70B3:'btlVoiceSet',
    0x70B4:'btlFadeOutWeapon', 0x70B5:'btlResetMotionSpeed', 0x70B6:'btlDistTargetFrameSpd', 0x70B7:'btlmesa',
    0x70B8:'btlSetSkipMode', 0x70B9:'btlGetCamWidth2', 0x70BA:'btlGetCamHeight2', 0x70BB:'btlMoveLeave',
    0x70BC:'btlWaitNomEff', 0x70BD:'btlWaitHitEff', 0x70BE:'btlGetChrDir', 0x70BF:'btlSetBindScale',
    0x70C0:'btlGetHeight', 0x70C1:'btlDistTarget2', 0x70C2:'btlGetTargetDirH', 0x70C3:'btlGetChrTargetDir2',
    0x70C4:'btlEquipWakkaWeapon', 0x70C5:'btlCheckRetBtlPos', 0x70C6:'btlGetCameraBuffer', 0x70C7:'btlGetCameraBufferFloat',
    0x70C8:'btlSoundEffect2', 0x70C9:'btlSoundEffect3', 0x70CA:'btlRegSoundEffect2', 0x70CB:'btlRegSoundEffect3',
    0x70CC:'btlSetOwnTarget', 0x70CD:'btlAddOwnTarget', 0x70CE:'btlSubOwnTarget', 0x70CF:'btlGetReverbe',
    0x70D0:'btlSetCameraSelectMode', 0x70D1:'btlGetNomEff', 0x70D2:'btlGetHitEff', 0x70D3:'btlSetNomEff',
    0x70D4:'btlSetHitEff', 0x70D5:'btlSetSummoner', 0x70D6:'btlGetAssumeDamage', 0x70D7:'btlSetDamageMotion',
    0x70D8:'btlSetAnimaChainOff', 0x70D9:'btlExeAnimaChainOff', 0x70DA:'btlGetFirstAttack', 0x70DB:'btlGetAnimaChainOff',
    0x70DC:'btlChangeChrNameID', 0x70DD:'btlSetDebugCount', 0x70DE:'btlGetSubTitle', 0x70DF:'btlCheckBtlScene',
    0x70E0:'btlGetReaction', 0x70E1:'btlGetNormalAttack', 0x70E2:'btlSetTexAnime', 0x70E3:'btlGetEffectMemory',
    0x70E4:'btlGetCalcResultLimit', 0x70E5:'btlSetNomEffReg', 0x70E6:'btlSetHitEffReg', 0x70E7:'btlSetRandomTarget',
    0x70E8:'btlGetGold', 0x70E9:'btlGetYoujinboType', 0x70EA:'btlSetYoujinboType', 0x70EB:'btlGetYoujinboRandom',
    0x70EC:'btlGetItemNum', 0x70ED:'btlGetItem', 0x70EE:'btlGetYoujinboCommand', 0x70EF:'btlSetEffSignal',
    0x70F0:'btlGetCameraCount', 0x70F1:'btlCommandClear', 0x70F2:'btlCommandSet', 0x70F3:'btlCheckMegasRandom',
    0x70F4:'btlGetCommandTarget', 0x70F5:'btlCheckUseCommand', 0x70F6:'btlInitCommandBuffer', 0x70F7:'btlSetCommandBuffer',
    0x70F8:'btlGetCommandBuffer', 0x70F9:'btlSearchChr3', 0x70FA:'btlSetMegasRandomCommand', 0x70FB:'btlGetCommandTargetSearch',
    0x70FC:'btlGetMegasRandomCommand', 0x70FD:'btlSetUpLimit', 0x70FE:'btlSetUpLimit2', 0x70FF:'btlSetDeltaTarget',
    0x7100:'btlCheckReqMotion', 0x7101:'btlGetFullCommand', 0x7102:'btlFaseTarget', 0x7103:'btlFaseTargetXYZ',
    0x7104:'btlSetCommandEffect', 0x7105:'btlWaitStone', 0x7106:'btlCheckGetCommand', 0x7107:'btlDirPosBasic2',
    0x7108:'btlDirBasic2', 0x7109:'btlSetAppear', 0x710A:'btlSetSummonTiming', 0x710B:'btlWaitSummonTiming',
    0x710C:'btlTerminateStone', 0x710D:'btlDefensePosOff', 0x710E:'btlGetWakkaLimitSkill', 0x710F:'btlGetWakkaLimitNum',
    0x7110:'btlMouseOn', 0x7111:'btlMouseOff', 0x7112:'btlDirMove2', 0x7113:'btlMonsterFarm',
    0x7114:'btlSphereMonitor', 0x7115:'btlDirResetLeave', 0x7116:'btlSetSummonDefenseEffect', 0x7117:'btlSetDeathCommand',
    0x7118:'btlSetSummonGameOver', 0x7119:'btlSetCounterFlag', 0x711A:'btlSetWind', 0x711B:'btlSetCameraStandard',
    0x711C:'btlSetGameOverEffNum', 0x711D:'btlSetShadowHeight', 0x711E:'BtlGetCommand3029Count', 0x711F:'BtlMsgDrawAmes',
    0x7120:'BtlMsgShow', 0x7121:'BtlMsgDrawAlbhed', 0x7122:'ChrSetAutoTalk', 0x7123:'ChrAttachWeapon',
    0x7124:'SetVoiceId', 0x7125:'ChrAttachWeapon', 0x7126:'btlSetChrNoDispose', 0x8000:'SetMapGroupDraw',
    0x8001:'RenderBit4OnOff', 0x8002:'FpRun', 0x8003:'FpStopAfterStart', 0x8004:'MapSpriteWait',
    0x8005:'MapSpriteWaitEnd', 0x8006:'MapJumpToEntrance', 0x8007:'FpRunAll', 0x8008:'FpFreeAll',
    0x8009:'FpBind', 0x800A:'mpfpbindpos', 0x800B:'FpUnbind', 0x800C:'FpSetDisp',
    0x800D:'FpShow', 0x800E:'MapPartGetCount', 0x800F:'MapPartShow', 0x8010:'MapPartHide',
    0x8011:'MapPartSetOffset', 0x8012:'MapPartGetOffsetX', 0x8013:'MapPartGetOffsetY', 0x8014:'MapPartSetZ',
    0x8015:'MapPartGetZ', 0x8016:'MapPartSetTexPos', 0x8017:'MapPartGetTexPosX', 0x8018:'MapPartGetTexPosY',
    0x8019:'MapPartSetSize', 0x801A:'MapPartGetWidth', 0x801B:'MapPartGetHeight', 0x801C:'MapPartAnimCount',
    0x801D:'MapPartSetFrame', 0x801E:'MapPartAnimeFlag0On', 0x801F:'MapPartAnimeFlag0Off', 0x8020:'MapPartAnimOn',
    0x8021:'MapPartAnimOff', 0x8022:'MapPartAnimMode', 0x8023:'BgSetScrOffset', 0x8024:'BgGetScrOffsetX',
    0x8025:'BgGetScrOffsetY', 0x8026:'SceneWaveC0Start', 0x8027:'SceneWaveC0Stop', 0x8028:'BgSetScrBank',
    0x8029:'BgGetScrBank', 0x802A:'SceneWaveDCStart', 0x802B:'SceneWaveDCStop', 0x802C:'BgLayerDrawOn',
    0x802D:'BgLayerDrawOff', 0x802E:'MapPartAnimRate', 0x802F:'MapPartLastFrame', 0x8030:'MapPartSetAlpha',
    0x8031:'MapPartGetAlpha', 0x8032:'GuideMapSetLimit', 0x8033:'GuideMapGetLimit', 0x8034:'FpDispDebug',
    0x8035:'FpRunGroup', 0x8036:'FpShowGroup', 0x8037:'FogSetParams', 0x8038:'FogSetParam0',
    0x8039:'FogGetParam0', 0x803A:'FogSetParam1', 0x803B:'FogGetParam1', 0x803C:'FogSetParam2',
    0x803D:'FogGetParam2', 0x803E:'FogSetColor', 0x803F:'FogSetRed', 0x8040:'FogSetGreen',
    0x8041:'FogSetBlue', 0x8042:'FogGetRed', 0x8043:'FogGetGreen', 0x8044:'FogGetBlue',
    0x8045:'BackSetColor', 0x8046:'BackSetRed', 0x8047:'BackSetGreen', 0x8048:'BackSetBlue',
    0x8049:'BackGetRed', 0x804A:'BackGetGreen', 0x804B:'BackGetBlue', 0x804C:'MapPartSetScale',
    0x804D:'MapPartSetScaleX', 0x804E:'MapPartSetScaleY', 0x804F:'MapPartScaleTo', 0x8050:'MapPartScaleX',
    0x8051:'MapPartScaleY', 0x8052:'MapPartSetPos', 0x8053:'MapPartSetX', 0x8054:'MapPartSetY',
    0x8055:'MapPartMoveTo', 0x8056:'MapPartPosX', 0x8057:'MapPartPosY', 0x8058:'FpSetStickChr',
    0x8059:'FpSetStickMap', 0x805A:'FpResetStick', 0x805B:'FpSetStickPos', 0x805C:'VideoAtEndSet',
    0x805D:'MapPartAnimeResetAll', 0x805E:'GuideSetMapNo', 0x805F:'FpFree', 0x8060:'FpGroupForceOff',
    0x8061:'RenderSetParam', 0x8062:'RenderParamOff', 0x8063:'SetFieldVec4', 0x8064:'SetFieldVec6',
    0x8065:'CheckDobj', 0x8066:'FpStopStatus', 0x8067:'FPm173Start', 0x8068:'FpM173End',
    0x8069:'FpSetStickDobj', 0x806A:'BgSetChadistEnable', 0x9000:'DebugPrint', 0xB000:'MovieStart',
    0xB001:'MovieWait', 0xB002:'DebugPrint', 0xB003:'MovieGetFrame', 0xB004:'MovieClose',
    0xB005:'DebugPrint', 0xB006:'MovieSetDolby', 0xB007:'DebugPrint', 0xB008:'DebugPrint',
    0xB009:'MovieCameraWait', 0xB00A:'MovieStartPicture', 0xB00B:'MovieDestroyWait', 0xB00C:'MovieGetTotalFrames',
    0xB00D:'MovieClearFlagBit16', 0xB00E:'DebugPrint', 0xB00F:'DebugPrint', 0xC000:'SaveEventToHost',
    0xC001:'SaveEventFromHost', 0xC002:'SetConfigHiragana', 0xC003:'MapLoad', 0xC004:'CaptureEnableKari',
    0xC005:'CaptureEnableKariOn', 0xC006:'CaptureEnableKariOff', 0xC007:'SetStartMapIndex', 0xC008:'VarAddressDropOne',
    0xC009:'SetEventMode', 0xC00B:'LoadBtlFieldParticle', 0xC00C:'LoadFieldParticle', 0xC00D:'SetConfigCreditName',
    0xC00E:'SqsSePlay', 0xC00F:'VarAddressDropZero', 0xC010:'StreamStandby', 0xC011:'StreamStart',
    0xC012:'StreamGetState', 0xC013:'SaveConfigHiragana', 0xC014:'GetConfigCreditName', 0xC015:'SepTransFromHost',
    0xC016:'SepPlaySimple', 0xC017:'SepStop', 0xC018:'SqsSetProjectBase', 0xC019:'MapLoadNoCache',
    0xC01A:'SndKickFoot', 0xC01B:'SndKickFoot', 0xC01C:'SndKickFoot', 0xC01D:'SndKickFoot',
    0xC01E:'SndKickFoot', 0xC01F:'SndKickFoot', 0xC020:'Echo', 0xC021:'Echo',
    0xC022:'EnableDrawGui', 0xC023:'ChrGetPos', 0xC024:'BtlEnd', 0xC025:'SetChrName',
    0xC026:'MusicStandby', 0xC027:'DebugCollectBits', 0xC028:'ImportantSetAll', 0xC029:'TurnSelectAngle',
    0xC02A:'OutputEncountStart', 0xC02B:'NoOp', 0xC02C:'Echo', 0xC02D:'SndKickFoot',
    0xC02E:'SndKickFoot', 0xC02F:'SetCameraWaterLevel', 0xC030:'CtrlGetRemoveClearsDebug', 0xC031:'MapLoadBtl',
    0xC032:'AlwaysTrue', 0xC033:'EnableGetTexture', 0xC034:'EnableSetTexture', 0xC035:'GetBindPcChr',
    0xC036:'FpSetDisp', 0xC037:'ChangeMacroText', 0xC038:'CdCallPair', 0xC039:'CdCall8',
    0xC03A:'ShoutStreamStart', 0xC03B:'FullItem', 0xC03C:'FullCommand', 0xC03D:'SetEffectFlag',
    0xC03E:'SepIsPlaying', 0xC03F:'SetSoundMode', 0xC040:'GetSoundMode', 0xC041:'SetSoundType',
    0xC042:'GetSoundType', 0xC043:'SepClearAll', 0xC044:'RestartSyncH', 0xC045:'GetSyncH',
    0xC046:'DropArg', 0xC047:'SaveEventGetFloat', 0xC048:'SaveEventSetFloat', 0xC049:'SaveEventGetU32',
    0xC04A:'SaveEventSetU32', 0xC04B:'SaveEventGetI16', 0xC04C:'SaveEventSetU16', 0xC04D:'SaveEventGetI8',
    0xC04E:'SaveEventSetU8', 0xC04F:'AlwaysTrue', 0xC050:'MovieStop', 0xC051:'SetTgs',
    0xC052:'GetTGS', 0xC053:'DropFour', 0xC054:'MemAlloc', 0xC055:'MemFree',
    0xC056:'CdRead', 0xC057:'CopyToSaveRam', 0xC058:'GetVarAddress', 0xC059:'SetCmdMenuPanel',
    0xC05A:'SndKickEvent', 0xC05B:'DebugPs2String', 0xC05C:'DebugPs2String', 0xC05D:'SetLang',
    0xD000:'DebugAbilityMap',
}

NATIVE_NAME_TO_ID = {name.lower(): fid for fid, name in ATEL_NATIVES.items()}


class Color:
    def __init__(self, enabled: bool):
        self.enabled = enabled

    def wrap(self, code: str, text: str) -> str:
        if not self.enabled:
            return text
        return f"\033[{code}m{text}\033[0m"

    def bold(self, t: str) -> str: return self.wrap("1", t)
    def dim(self, t: str) -> str: return self.wrap("2", t)
    def red(self, t: str) -> str: return self.wrap("31", t)
    def green(self, t: str) -> str: return self.wrap("32", t)
    def yellow(self, t: str) -> str: return self.wrap("33", t)
    def blue(self, t: str) -> str: return self.wrap("34", t)
    def magenta(self, t: str) -> str: return self.wrap("35", t)
    def cyan(self, t: str) -> str: return self.wrap("36", t)


def opcode_name(op: int) -> str:
    return ATEL_OPCODES.get(op, f"OP_{op:02X}")


def native_name(func_id: int) -> str:
    return ATEL_NATIVES.get(func_id, "")


def format_native(func_id: int) -> str:
    if func_id < 0:
        return "-"
    name = native_name(func_id)
    return f"0x{func_id:04X} ({name})" if name else f"0x{func_id:04X}"


def parse_int(token: str) -> int:
    return int(token, 0)


def parse_native_id(token: str) -> int:
    try:
        return int(token, 0)
    except ValueError:
        key = token.lower()
        if key in NATIVE_NAME_TO_ID:
            return NATIVE_NAME_TO_ID[key]
        matches = [(fid, name) for fid, name in ATEL_NATIVES.items() if key in name.lower()]
        if len(matches) == 1:
            return matches[0][0]
        if matches:
            sample = ", ".join(f"0x{fid:04X}:{n}" for fid, n in matches[:5])
            raise ValueError(f"ambiguous native name '{token}' (matches: {sample})")
        raise ValueError(f"unknown native function '{token}'")


class AtelClient:
    """Thread-safe line-delimited JSON TCP client with async event reader."""

    def __init__(self, host: str, port: int, on_event=None):
        self.host = host
        self.port = port
        self.on_event = on_event
        self.sock = None
        self._lock = threading.Lock()
        self._next_id = 1
        self._pending = {}
        self._events = queue.Queue()
        self._closed = False
        self._reader = None

    def connect(self, wait_seconds: float = 0.0):
        deadline = time.monotonic() + max(0.0, wait_seconds)
        last_err = None
        while True:
            try:
                s = socket.create_connection((self.host, self.port), timeout=5.0)
                s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
                s.settimeout(None)
                self.sock = s
                self._closed = False
                self._reader = threading.Thread(target=self._read_loop, daemon=True)
                self._reader.start()
                return
            except OSError as e:
                last_err = e
                if time.monotonic() >= deadline:
                    raise ConnectionError(f"Cannot connect to {self.host}:{self.port}: {last_err}") from e
                time.sleep(0.1)

    def close(self):
        self._closed = True
        if self.sock:
            try:
                self.sock.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
            try:
                self.sock.close()
            except OSError:
                pass
            self.sock = None

    def _read_loop(self):
        buf = b""
        while not self._closed and self.sock:
            try:
                chunk = self.sock.recv(65536)
            except OSError:
                break
            if not chunk:
                break
            buf += chunk
            while b"\n" in buf:
                line, buf = buf.split(b"\n", 1)
                text = line.decode("utf-8", "replace").strip()
                if not text:
                    continue
                try:
                    msg = json.loads(text)
                except json.JSONDecodeError:
                    continue
                if "id" in msg and msg["id"] is not None:
                    with self._lock:
                        q = self._pending.pop(msg["id"], None)
                    if q is not None:
                        q.put(msg)
                elif "event" in msg:
                    self._events.put(msg)
                    if self.on_event:
                        try:
                            self.on_event(msg)
                        except Exception:
                            pass
        self._closed = True
        with self._lock:
            for q in self._pending.values():
                q.put({"ok": False, "error": "connection closed"})
            self._pending.clear()

    def call(self, cmd: str, timeout: float = 10.0, **params) -> dict:
        if self._closed or not self.sock:
            raise ConnectionError("Not connected")
        q = queue.Queue(maxsize=1)
        with self._lock:
            req_id = self._next_id
            self._next_id += 1
            self._pending[req_id] = q
        payload = dict(params)
        payload["id"] = req_id
        payload["cmd"] = cmd
        raw = (json.dumps(payload, separators=(",", ":")) + "\n").encode("utf-8")
        try:
            self.sock.sendall(raw)
        except OSError as e:
            with self._lock:
                self._pending.pop(req_id, None)
            raise ConnectionError(f"Send failed: {e}") from e
        try:
            return q.get(timeout=timeout)
        except queue.Empty as e:
            with self._lock:
                self._pending.pop(req_id, None)
            raise TimeoutError(f"Timed out waiting for '{cmd}' response") from e

    def wait_event(self, event_name: str, timeout: float = 10.0):
        deadline = time.monotonic() + timeout
        while True:
            rem = deadline - time.monotonic()
            if rem <= 0:
                return None
            try:
                ev = self._events.get(timeout=min(0.1, rem))
                if ev.get("event") == event_name:
                    return ev
            except queue.Empty:
                if self._closed:
                    return None

    def drain_events(self):
        while not self._events.empty():
            try:
                self._events.get_nowait()
            except queue.Empty:
                break


class AtelDebuggerCLI:
    COMMANDS = [
        "status", "workers", "disasm", "regs", "vars", "setvar",
        "pause", "continue", "step", "step_frame",
        "bp", "bp_add", "bp_del", "bp_list",
        "trace", "jump", "watch", "lookup", "stop_game", "help", "quit", "detach",
    ]

    def __init__(self, client: AtelClient, color: Color, raw_json: bool = False):
        self.client = client
        self.c = color
        self.raw_json = raw_json
        self.last_ctrl = 0
        self.last_worker = 0
        self._suppress_async = False

    def handle_async_event(self, ev: dict):
        if self._suppress_async:
            return
        if self.raw_json:
            print(json.dumps(ev), flush=True)
            return
        kind = ev.get("event")
        if kind == "paused":
            reason = ev.get("reason", "?")
            ctrl = ev.get("ctrl", -1)
            worker = ev.get("worker", -1)
            pc = ev.get("pc", -1)
            op = ev.get("op", -1)
            arg = ev.get("arg", 0)
            bp_id = ev.get("bp_id", 0)
            if ctrl >= 0 and worker >= 0:
                self.last_ctrl = ctrl
                self.last_worker = worker
            extra = f" bp#{bp_id}" if bp_id else ""
            op_str = ""
            if op >= 0:
                mnem = opcode_name(op)
                if op in (0x35, 0x58):
                    op_str = f" | {mnem} {format_native(arg)}"
                else:
                    op_str = f" | {mnem} 0x{arg:04X}"
            print(
                f"\n{self.c.yellow('[PAUSED]')} reason={self.c.bold(reason)}{extra} "
                f"vsync={ev.get('vsync')} ctrl={ctrl} worker={worker} pc=0x{max(pc, 0):04X}{op_str}",
                flush=True,
            )
        elif kind == "trace":
            tk = ev.get("kind")
            vs = ev.get("vsync")
            if tk == "native":
                func = ev.get("func", 0)
                loc = f"c{ev.get('ctrl')}:w{ev.get('worker')}@0x{ev.get('pc', 0):04X}"
                print(
                    f"{self.c.dim(f'[v{vs}]')} "
                    f"{self.c.cyan(loc)} "
                    f"CALL {self.c.green(format_native(func))}",
                    flush=True,
                )
            elif tk == "event":
                print(
                    f"{self.c.dim(f'[v{vs}]')} "
                    f"{self.c.magenta('EVENT')} event={ev.get('event_id')} map={ev.get('map_id')}",
                    flush=True,
                )

    def _print_res(self, res: dict) -> bool:
        if self.raw_json:
            print(json.dumps(res), flush=True)
            return bool(res.get("ok"))
        if not res.get("ok"):
            print(f"{self.c.red('error:')} {res.get('error', 'unknown error')}", flush=True)
            return False
        return True

    def format_instruction(self, ins: dict) -> str:
        pc = ins["pc"]
        op = ins["op"]
        arg = ins["arg"]
        has_arg = ins["has_arg"]
        is_pc = ins.get("is_pc", False)
        mnem = opcode_name(op)
        marker = self.c.yellow("=>") if is_pc else "  "
        addr = self.c.cyan(f"0x{pc:04X}")
        raw_bytes = self.c.dim(f"{ins.get('bytes', ''):<6}")

        operand = ""
        annot = ""
        if has_arg:
            if op in (0x35, 0x58):
                operand = self.c.green(format_native(arg))
            elif op == 0x2E:
                s16 = arg - 0x10000 if arg >= 0x8000 else arg
                operand = f"{s16} (0x{arg:04X})"
            else:
                operand = f"0x{arg:04X}"
        if "const_int" in ins:
            annot = self.c.dim(f"  ; int={ins['const_int']}")
        elif "const_float" in ins and ins["const_float"] is not None:
            annot = self.c.dim(f"  ; float={ins['const_float']}")
        elif "jump_target" in ins:
            annot = self.c.magenta(f"  -> 0x{ins['jump_target']:04X}")

        mnem_col = self.c.bold(f"{mnem:<11}")
        return f"{marker} {addr}  {raw_bytes}  {mnem_col} {operand}{annot}"

    def print_status(self, res: dict):
        if not self._print_res(res) or self.raw_json:
            return
        state = self.c.yellow(f"PAUSED ({res['pause_reason']})") if res["paused"] else self.c.green("RUNNING")
        print(
            f"{self.c.bold('FFX ATEL Debugger')} | {state} | "
            f"vsync={res['vsync']} frame={res['frame']} | "
            f"event={self.c.cyan(str(res['event_id']))} map={self.c.cyan(str(res['map_id']))} "
            f"story={res['story_progress']}"
        )
        print(
            f"  battle={res['battle_status']} movie={res['movie_mode']} menu={res['menu_mode']} | "
            f"controllers={res['active_controllers']} workers={res['total_workers']} | "
            f"bps={res['bp_count']} trace={'on' if res['trace'] else 'off'}"
        )
        if res.get("cur_worker", -1) >= 0:
            self.last_ctrl = res["cur_ctrl"]
            self.last_worker = res["cur_worker"]
            op = res.get("cur_op", -1)
            arg = res.get("cur_arg", 0)
            op_txt = f"{opcode_name(op)} {format_native(arg) if op in (0x35, 0x58) else f'0x{arg:04X}'}" if op >= 0 else ""
            print(f"  current: ctrl={res['cur_ctrl']} worker={res['cur_worker']} pc=0x{max(res['cur_pc'], 0):04X} {op_txt}")

    def print_workers(self, res: dict):
        if not self._print_res(res) or self.raw_json:
            return
        workers = res.get("workers", [])
        if not workers:
            print("(no active ATEL workers)")
            return
        hdr = f"{'C':>1} {'ID':>3} {'TYP':>3} {'ENT':>3} {'SL':>2} {'PC':>6} {'EN':>2} {'IN':>2} {'ST':>2} {'STK':>3} {'CHR':>4} {'WAIT'}"
        print(self.c.bold(hdr))
        print("-" * 78)
        for w in workers:
            pc_s = f"0x{w['pc']:04X}" if w["pc"] >= 0 else "  none"
            chr_s = str(w["chr_id"]) if w["chr_id"] >= 0 else "-"
            wait_s = format_native(w["wait_func"]) if w["wait_func"] >= 0 else (
                f"sig(k={w['wait_kind']})" if w["wait_kind"] else "-"
            )
            line = (
                f"{w['ctrl']:>1} {w['id']:>3} {w['type']:>3} {w['entry']:>3} {w['slot']:>2} "
                f"{pc_s:>6} {w['enabled']:>2} {w['init_done']:>2} {w['exec_state']:>2} "
                f"{w['stack_depth']:>3} {chr_s:>4} {wait_s}"
            )
            if w["enabled"] and w["pc"] >= 0:
                print(line)
            else:
                print(self.c.dim(line))

    def print_disasm(self, res: dict):
        if not self._print_res(res) or self.raw_json:
            return
        print(self.c.bold(f"Disassembly ctrl={res['ctrl']} worker={res['worker']} (pc=0x{res['pc']:04X}, size=0x{res['code_bytes']:X}):"))
        for ins in res.get("instructions", []):
            print(self.format_instruction(ins))

    def print_regs(self, res: dict):
        if not self._print_res(res) or self.raw_json:
            return
        print(
            self.c.bold(f"Registers ctrl={res['ctrl']} worker={res['worker']} slot={res['slot']} ")
            + f"pc=0x{max(res['pc'], 0):04X} entry={res['entry']} call_depth={res['call_depth']} "
            + f"wait={format_native(res['wait_func'])}"
        )
        ir = " ".join(f"I{i}={v} (0x{v & 0xFFFFFFFF:X})" for i, v in enumerate(res["int_regs"]))
        print(f"  Actor intRegs:  {ir}")
        fr = " ".join(f"F{i}={v}" for i, v in enumerate(res["float_regs"]))
        print(f"  Actor floatRegs:{fr}")
        print(
            f"  Bind regs:      R0={res['bind_int_regs'][0]} R1={res['bind_int_regs'][1]} "
            f"F={res['bind_float_reg']}"
        )
        print(f"  Script values:  args={res['script_args']} scalar={res['script_scalar']}")
        if res["call_depth"] > 0:
            frames = [
                f"actor={res['call_actors'][i]}->ret=0x{res['return_offsets'][i]:04X}"
                for i in range(res["call_depth"])
            ]
            print(f"  Call stack:     {', '.join(frames)}")
        stack = res.get("stack", [])
        if stack:
            items = [
                f"[{i}] {e['type']}:{e['value']}"
                for i, e in enumerate(stack)
            ]
            print(f"  Stack ({len(stack)}):     " + ", ".join(items))
        else:
            print("  Stack (0):      (empty)")

    def print_vars(self, res: dict):
        if not self._print_res(res) or self.raw_json:
            return
        bank = res["bank"]
        start = res["start"]
        width = res["width"]
        vals = res["values"]
        print(self.c.bold(f"Variables [{bank}] start=0x{start:X} count={len(vals)} width={width} (bank_size=0x{res['total_size']:X}):"))
        per_row = 16 if width == 1 else (8 if width == 2 else 4)
        hex_w = width * 2
        for i in range(0, len(vals), per_row):
            row = vals[i:i + per_row]
            off = start + i * width
            hex_part = " ".join(f"{v:0{hex_w}X}" for v in row)
            print(f"  {self.c.cyan(f'0x{off:04X}')}: {hex_part}")

    def print_bps(self, res: dict):
        if not self._print_res(res) or self.raw_json:
            return
        bps = res.get("breakpoints", [])
        if not bps:
            print("(no breakpoints)")
            return
        for bp in bps:
            val = format_native(bp["value"]) if bp["kind"] == "native" else f"0x{bp['value']:04X}"
            flt = []
            if bp["ctrl"] >= 0: flt.append(f"ctrl={bp['ctrl']}")
            if bp["worker"] >= 0: flt.append(f"worker={bp['worker']}")
            if bp["event"] >= 0: flt.append(f"event={bp['event']}")
            flt_s = f" [{', '.join(flt)}]" if flt else ""
            print(f"  #{bp['id']:<3} {bp['kind']:<6} {val}{flt_s}  hits={bp['hits']}")

    def run_watch(self, interval: float = 0.25):
        print("Entering live watch mode (press Ctrl-C to return)...")
        self._suppress_async = True
        try:
            while True:
                st = self.client.call("status")
                wk = self.client.call("workers", ctrl=0)
                sys.stdout.write("\033[2J\033[H")
                self.print_status(st)
                print()
                workers = [w for w in wk.get("workers", []) if w["enabled"] and w["pc"] >= 0]
                self.print_workers({"ok": True, "workers": workers[:16]})
                if workers:
                    print()
                    dis = self.client.call("disasm", ctrl=workers[0]["ctrl"], worker=workers[0]["id"], count=8)
                    self.print_disasm(dis)
                sys.stdout.flush()
                time.sleep(interval)
        except KeyboardInterrupt:
            print("\nExited watch mode.")
        finally:
            self._suppress_async = False

    def execute_command(self, line: str) -> bool:
        """Execute a single CLI command. Returns False to exit REPL."""
        parts = shlex.split(line)
        if not parts:
            return True
        cmd = parts[0].lower()
        args = parts[1:]

        if cmd in ("quit", "q", "exit", "detach"):
            try:
                res = self.client.call("quit", timeout=2.0)
                self._print_res(res)
            except Exception:
                pass
            return False

        if cmd in ("help", "h", "?"):
            print(
                "Commands:\n"
                "  status (st)                               Show VM & game status\n"
                "  workers [ctrl] (w)                        List active ATEL workers\n"
                "  disasm [worker] [count] [pc] [ctrl] (d)   Disassemble worker bytecode\n"
                "  decompile [worker] [count] [pc] [ctrl] (dec) Decompile worker to C pseudocode\n"
                "  regs [worker] [ctrl] (r)                  Dump worker stack & registers\n"
                "  vars <save|common|share|private|flags> [start] [count] [width] [worker] (v)\n"
                "  setvar <bank> <index> <value> [width] [worker] (sv)\n"
                "  pause (p)                                 Pause ATEL execution\n"
                "  continue (c)                              Resume ATEL execution\n"
                "  step [count] (s)                          Single-step ATEL opcodes\n"
                "  step_frame [count] (sf)                   Advance N vertical blanks and pause\n"
                "  bp add <pc|native> <val|name> [worker=N] [ctrl=N] [event=N]\n"
                "  bp del <id|all>                           Delete breakpoint(s)\n"
                "  bp list (bl)                              List breakpoints\n"
                "  wp add <bank> <offset> [width=2] [ctrl=0] [worker=0]  Add variable/memory watchpoint\n"
                "  wp del <id|all>                           Delete watchpoint(s)\n"
                "  wp list (wl)                              List watchpoints\n"
                "  patch <offset> <hexbytes> [worker] [ctrl] Live-patch ATEL bytecode in RAM\n"
                "  reload [path] [ctrl] [worker]             Hot-reload script file or reload current event\n"
                "  sym [name offset]                         List or define symbolic variable names\n"
                "  trace <on|off> (t)                        Stream live native calls & event changes\n"
                "  jump <event_id> [entry] (j)               Trigger live event jump\n"
                "  watch [interval_sec]                      Live auto-refreshing dashboard\n"
                "  lookup <name_or_hex>                      Search ATEL native function table\n"
                "  stop_game                                 Cleanly stop remote ffx process\n"
                "  quit (q)                                  Detach and exit debugger"
            )
            return True

        if cmd in ("status", "st"):
            self.print_status(self.client.call("status"))
        elif cmd in ("workers", "w"):
            ctrl = parse_int(args[0]) if args else -1
            self.print_workers(self.client.call("workers", ctrl=ctrl))
        elif cmd in ("disasm", "d"):
            worker = parse_int(args[0]) if len(args) >= 1 else self.last_worker
            count = parse_int(args[1]) if len(args) >= 2 else 16
            pc = parse_int(args[2]) if len(args) >= 3 else -1
            ctrl = parse_int(args[3]) if len(args) >= 4 else self.last_ctrl
            self.last_worker = worker
            self.last_ctrl = ctrl
            self.print_disasm(self.client.call("disasm", ctrl=ctrl, worker=worker, count=count, pc=pc))
        elif cmd in ("decompile", "dec"):
            worker = parse_int(args[0]) if len(args) >= 1 else self.last_worker
            count = parse_int(args[1]) if len(args) >= 2 else 48
            pc = parse_int(args[2]) if len(args) >= 3 else -1
            ctrl = parse_int(args[3]) if len(args) >= 4 else self.last_ctrl
            self.last_worker = worker
            self.last_ctrl = ctrl
            res = self.client.call("disasm", ctrl=ctrl, worker=worker, count=count, pc=pc)
            if self._print_res(res) and not self.raw_json:
                lines = decompile_instructions(res.get("instructions", []), ATEL_NATIVES, getattr(self, "user_syms", {}))
                print(self.c.bold(f"/* Decompiled ctrl={res['ctrl']} worker={res['worker']} (PC=0x{res['pc']:04X}) */"))
                for ln in lines:
                    if ln["label"]:
                        print(self.c.yellow(f"{ln['label']}:"))
                    mark = self.c.green("=> ") if ln["is_pc"] else "   "
                    cmt = f"  // {ln['comment']}" if ln["comment"] else ""
                    print(f"{mark}0x{ln['pc']:04X}  {ln['code']}{cmt}")
        elif cmd in ("wp", "watch_add", "watch_del", "watch_list", "wl"):
            sub = "list"
            sub_args = args
            if cmd == "watch_add":
                sub = "add"
            elif cmd == "watch_del":
                sub = "del"
            elif cmd in ("watch_list", "wl"):
                sub = "list"
            elif args:
                sub = args[0].lower()
                sub_args = args[1:]
            if sub == "list":
                res = self.client.call("watch_list")
                if self._print_res(res) and not self.raw_json:
                    ws = res.get("watches", [])
                    if not ws:
                        print("(no watchpoints)")
                    for w in ws:
                        sym = KNOWN_SYMBOLS.get((w["bank"], w["offset"]), "")
                        stag = f" ({sym})" if sym else ""
                        print(f"  #{w['id']}  {w['bank']}[0x{w['offset']:X}]{stag} w={w['width']} val={w['value']} (0x{w['value'] & 0xFFFFFFFF:X}) hits={w['hits']}")
            elif sub == "add":
                if len(sub_args) < 2:
                    print("usage: wp add <save|common|share|private|flags|mem> <offset> [width=2] [ctrl=0] [worker=0]")
                    return True
                bank = sub_args[0]
                offset = parse_int(sub_args[1])
                width = parse_int(sub_args[2]) if len(sub_args) >= 3 else 2
                ctrl = parse_int(sub_args[3]) if len(sub_args) >= 4 else self.last_ctrl
                worker = parse_int(sub_args[4]) if len(sub_args) >= 5 else self.last_worker
                res = self.client.call("watch_add", bank=bank, offset=offset, width=width, ctrl=ctrl, worker=worker)
                if self._print_res(res) and not self.raw_json:
                    print(f"added watchpoint #{res['watch_id']}: {res['bank']}[0x{res['offset']:X}] w={res['width']} (current={res['value']})")
            elif sub in ("del", "rm", "remove"):
                if not sub_args:
                    print("usage: wp del <id|all>")
                    return True
                target = "all" if sub_args[0].lower() == "all" else parse_int(sub_args[0])
                res = self.client.call("watch_del", watch_id=target)
                if self._print_res(res) and not self.raw_json:
                    print(f"removed {res['removed']} watchpoint(s)")
        elif cmd == "patch":
            if len(args) < 2:
                print("usage: patch <offset> <hexbytes> [worker] [ctrl]")
                return True
            offset = parse_int(args[0])
            hexbytes = args[1]
            worker = parse_int(args[2]) if len(args) >= 3 else self.last_worker
            ctrl = parse_int(args[3]) if len(args) >= 4 else self.last_ctrl
            res = self.client.call("patch", ctrl=ctrl, worker=worker, offset=offset, bytes=hexbytes)
            if self._print_res(res) and not self.raw_json:
                print(f"patched ctrl={res['ctrl']} +0x{res['offset']:04X}: {res['old_bytes']} -> {res['new_bytes']}")
        elif cmd == "patch_const":
            if len(args) < 3:
                print("usage: patch_const <float|int> <index> <value> [worker] [ctrl]")
                return True
            kind = args[0].lower()
            index = parse_int(args[1])
            val = float(args[2]) if kind == "float" else parse_int(args[2])
            worker = parse_int(args[3]) if len(args) >= 4 else self.last_worker
            ctrl = parse_int(args[4]) if len(args) >= 5 else self.last_ctrl
            res = self.client.call("patch_const", ctrl=ctrl, worker=worker, kind=kind, index=index, value=val)
            if self._print_res(res) and not self.raw_json:
                print(f"patched {res['kind']} const[{res['index']}]: {res['old_value']} -> {res['value']}")
        elif cmd == "reload":
            path = args[0] if len(args) >= 1 else ""
            ctrl = parse_int(args[1]) if len(args) >= 2 else self.last_ctrl
            worker = parse_int(args[2]) if len(args) >= 3 else self.last_worker
            res = self.client.call("reload", ctrl=ctrl, worker=worker, path=path)
            if self._print_res(res) and not self.raw_json:
                print(f"reload ({res.get('mode')}): {res}")
        elif cmd == "sym":
            if not hasattr(self, "user_syms"):
                self.user_syms = {}
            if len(args) >= 2:
                self.user_syms[args[0]] = args[1]
                print(f"symbol {args[0]} = {args[1]}")
            else:
                for (b, off), name in sorted(KNOWN_SYMBOLS.items()):
                    print(f"  {b}[0x{off:04X}]  {name}")
                for k, v in sorted(self.user_syms.items()):
                    print(f"  user {k}  {v}")
        elif cmd in ("regs", "r"):
            worker = parse_int(args[0]) if len(args) >= 1 else self.last_worker
            ctrl = parse_int(args[1]) if len(args) >= 2 else self.last_ctrl
            self.last_worker = worker
            self.last_ctrl = ctrl
            self.print_regs(self.client.call("regs", ctrl=ctrl, worker=worker))
        elif cmd in ("vars", "v"):
            bank = args[0] if len(args) >= 1 else "save"
            start = parse_int(args[1]) if len(args) >= 2 else 0
            count = parse_int(args[2]) if len(args) >= 3 else 64
            width = parse_int(args[3]) if len(args) >= 4 else 1
            worker = parse_int(args[4]) if len(args) >= 5 else self.last_worker
            self.print_vars(self.client.call("vars", bank=bank, start=start, count=count, width=width, worker=worker))
        elif cmd in ("setvar", "sv"):
            if len(args) < 3:
                print("usage: setvar <bank> <index> <value> [width] [worker]")
                return True
            bank = args[0]
            idx = parse_int(args[1])
            val = parse_int(args[2])
            width = parse_int(args[3]) if len(args) >= 4 else 1
            worker = parse_int(args[4]) if len(args) >= 5 else self.last_worker
            res = self.client.call("setvar", bank=bank, index=idx, value=val, width=width, worker=worker)
            if self._print_res(res) and not self.raw_json:
                print(f"setvar {bank}[0x{idx:X}] (w={width}): 0x{res['old_value']:X} -> 0x{res['value']:X}")
        elif cmd in ("pause", "p"):
            self.client.drain_events()
            res = self.client.call("pause")
            if self._print_res(res) and not res.get("paused"):
                self.client.wait_event("paused", timeout=5.0)
        elif cmd in ("continue", "cont", "c"):
            res = self.client.call("continue")
            if self._print_res(res) and not self.raw_json:
                print("resumed")
        elif cmd in ("step", "s"):
            count = parse_int(args[0]) if args else 1
            self.client.drain_events()
            res = self.client.call("step", count=count)
            if self._print_res(res):
                self.client.wait_event("paused", timeout=5.0)
        elif cmd in ("step_frame", "sf"):
            count = parse_int(args[0]) if args else 1
            self.client.drain_events()
            res = self.client.call("step_frame", count=count)
            if self._print_res(res):
                self.client.wait_event("paused", timeout=10.0)
        elif cmd in ("bp", "b", "bp_add", "bp_del", "bp_list", "bl"):
            sub = "list"
            sub_args = args
            if cmd == "bp_add":
                sub = "add"
            elif cmd == "bp_del":
                sub = "del"
            elif cmd in ("bp_list", "bl"):
                sub = "list"
            elif args:
                sub = args[0].lower()
                sub_args = args[1:]

            if sub == "list":
                self.print_bps(self.client.call("bp_list"))
            elif sub == "add":
                if len(sub_args) < 2:
                    print("usage: bp add <pc|native> <value|name> [worker=N] [ctrl=N] [event=N]")
                    return True
                kind = sub_args[0].lower()
                val = parse_native_id(sub_args[1]) if kind in ("native", "call", "func") else parse_int(sub_args[1])
                kw = {"worker": -1, "ctrl": -1, "event": -1}
                for tok in sub_args[2:]:
                    if "=" in tok:
                        k, v = tok.split("=", 1)
                        if k in kw:
                            kw[k] = parse_int(v)
                res = self.client.call("bp_add", kind=kind, value=val, **kw)
                if self._print_res(res) and not self.raw_json:
                    bp = res["bp"]
                    vtxt = format_native(bp["value"]) if bp["kind"] == "native" else f"0x{bp['value']:04X}"
                    print(f"added breakpoint #{bp['id']}: {bp['kind']} {vtxt}")
            elif sub in ("del", "rm", "remove"):
                if not sub_args:
                    print("usage: bp del <id|all>")
                    return True
                target = "all" if sub_args[0].lower() == "all" else parse_int(sub_args[0])
                res = self.client.call("bp_del", bp_id=target)
                if self._print_res(res) and not self.raw_json:
                    print(f"removed {res['removed']} breakpoint(s)")
            else:
                print(f"unknown bp subcommand '{sub}' (use add, del, list)")
        elif cmd in ("trace", "t"):
            if not args or args[0].lower() not in ("on", "off", "1", "0"):
                print("usage: trace <on|off>")
                return True
            en = args[0].lower() in ("on", "1")
            res = self.client.call("trace", enabled=en)
            if self._print_res(res) and not self.raw_json:
                print(f"trace {'enabled' if res['trace'] else 'disabled'}")
        elif cmd in ("jump", "j"):
            if not args:
                print("usage: jump <event_id> [entry]")
                return True
            ev = parse_int(args[0])
            ent = parse_int(args[1]) if len(args) >= 2 else 0
            res = self.client.call("jump", event_id=ev, entry=ent)
            if self._print_res(res) and not self.raw_json:
                print(f"queued jump to event {ev} (entry {ent})")
        elif cmd == "watch":
            interval = float(args[0]) if args else 0.25
            self.run_watch(interval)
        elif cmd == "lookup":
            if not args:
                print("usage: lookup <name_or_hex>")
                return True
            q = args[0].lower()
            try:
                fid = int(q, 0)
                print(f"  {format_native(fid)}")
            except ValueError:
                hits = [(fid, n) for fid, n in sorted(ATEL_NATIVES.items()) if q in n.lower()]
                for fid, n in hits[:40]:
                    print(f"  0x{fid:04X}  {n}")
                if not hits:
                    print("  (no matches)")
        elif cmd == "stop_game":
            res = self.client.call("stop_game")
            self._print_res(res)
            return False
        else:
            print(f"unknown command '{cmd}' (type 'help')")
        return True

    def repl(self):
        if readline is not None:
            def completer(text, state):
                opts = [c for c in self.COMMANDS if c.startswith(text)]
                return opts[state] if state < len(opts) else None
            readline.set_completer(completer)
            readline.parse_and_bind("tab: complete")

        print(self.c.bold(f"Connected to FFX ATEL Debugger at {self.client.host}:{self.client.port}"))
        print("Type 'help' for commands, 'watch' for live dashboard, 'quit' to detach.")
        self.execute_command("status")
        while not self.client._closed:
            try:
                line = input(self.c.cyan("atel> "))
            except (EOFError, KeyboardInterrupt):
                print()
                break
            line = line.strip()
            if not line:
                continue
            try:
                if not self.execute_command(line):
                    break
            except Exception as e:
                print(f"{self.c.red('error:')} {e}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Final Fantasy X ATEL Remote Debugger")
    parser.add_argument("--host", default="127.0.0.1", help="Debug server host (default: 127.0.0.1)")
    parser.add_argument("--port", type=int, default=19999, help="Debug server port (default: 19999)")
    parser.add_argument("--exec", dest="exec_cmds", default=None,
                        help="Non-interactive semicolon-separated commands to execute and exit")
    parser.add_argument("--json", action="store_true", help="Output raw JSON responses")
    parser.add_argument("--no-color", action="store_true", help="Disable ANSI colors")
    parser.add_argument("--wait-connect", type=float, default=5.0,
                        help="Retry connecting for up to N seconds (default: 5.0)")
    args = parser.parse_args()

    use_color = (not args.no_color) and (not args.json) and sys.stdout.isatty()
    color = Color(use_color)

    cli = None
    client = AtelClient(args.host, args.port)
    cli = AtelDebuggerCLI(client, color, raw_json=args.json)
    client.on_event = cli.handle_async_event

    try:
        client.connect(wait_seconds=args.wait_connect)
    except ConnectionError as e:
        print(f"error: {e}", file=sys.stderr)
        return 1

    try:
        if args.exec_cmds is not None:
            for raw_cmd in args.exec_cmds.split(";"):
                cmd = raw_cmd.strip()
                if not cmd:
                    continue
                if not cli.execute_command(cmd):
                    break
        else:
            cli.repl()
    finally:
        client.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
