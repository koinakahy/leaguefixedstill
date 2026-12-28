#pragma once
#include <cstdint>

// ARM64 Carrom module RVAs and native member byte displacements.
// Add the loaded module base ONLY to RVAs, never to Field_* values.
// @ida anchors are read by update_offsets.py; do not remove them.
// Field/layout offsets require decompiler or IDA type review on each update.
// @image {"file":"libgame-CARROM-GooglePlay-Gold-Release-Module-1486.so","sha256":"9a48abef43cc9c81e7c3cb21ba3e451a7f1403a1fc00858dc9ebb0e0ffae923d","processor":"ARM","bits":64}
#define CRM_GAME_LIBRARY "libgame-CARROM-GooglePlay-Gold-Release-Module-1486.so"

namespace offsets {
// ClassNameLowerBound; reason=No unique symbolic/selector/function anchor. Find from NativeAutoQueue.h:56.
inline constexpr uintptr_t ClassNameLowerBound = 0x1000000; // module RVA. @ida {"kind":"manual","reason":"No unique symbolic/selector/function anchor"}
// PhysicsTickSeconds; reason=No unique symbolic/selector/function anchor. Find from Main.cpp:1070.
inline constexpr uintptr_t PhysicsTickSeconds = 0x12CA9A8; // module RVA. @ida {"kind":"manual","reason":"No unique symbolic/selector/function anchor"}
// Symbol_ZTS21MatchControllerCarrom; symbol=_ZTS21MatchControllerCarrom. Find from NativeMatchContext.h:74, NativeMatchContext.h:75.
inline constexpr uintptr_t Symbol_ZTS21MatchControllerCarrom = 0x12F49C1; // module RVA. @ida {"kind":"symbol","symbol":"_ZTS21MatchControllerCarrom","function":false}
// Symbol_ZTS23MatchControllerDiscPool; symbol=_ZTS23MatchControllerDiscPool. Find from NativeMatchContext.h:74.
inline constexpr uintptr_t Symbol_ZTS23MatchControllerDiscPool = 0x12F4E39; // module RVA. @ida {"kind":"symbol","symbol":"_ZTS23MatchControllerDiscPool","function":false}
// Symbol_ZTS26MatchControllerPointCarrom; symbol=_ZTS26MatchControllerPointCarrom. Find from NativeMatchContext.h:70.
inline constexpr uintptr_t Symbol_ZTS26MatchControllerPointCarrom = 0x12F6636; // module RVA. @ida {"kind":"symbol","symbol":"_ZTS26MatchControllerPointCarrom","function":false}
// Symbol_ZTS28MatchControllerPointDiscPool; symbol=_ZTS28MatchControllerPointDiscPool. Find from NativeMatchContext.h:70.
inline constexpr uintptr_t Symbol_ZTS28MatchControllerPointDiscPool = 0x12F6812; // module RVA. @ida {"kind":"symbol","symbol":"_ZTS28MatchControllerPointDiscPool","function":false}
// TextStart; segment=.text. Find from NativeAutoQueue.h:56, NativeAutoQueue.h:240, NativeMatchContext.h:168.
inline constexpr uintptr_t TextStart = 0x1880BE0; // module RVA. @ida {"kind":"boundary","segment":".text","edge":"start","delta":0}
// TableStateCopyContainer; segment=.text. Find from Main.cpp:1065.
inline constexpr uintptr_t TableStateCopyContainer = 0x1893F2C; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"fd 7b bc a9 f8 5f 01 a9 f6 57 02 a9 f4 4f 03 a9 fd 03 00 91 29 20 40 a9 f4 03 01 aa f3 03 00 aa 09 20 00 a9 ?? ?? ?? ?? 01 21 00 91 20 00 80 52 ?? ?? ?? ?? 60 42 00 91 81 42 00 91 ?? ?? ?? ?? 80 9a 40 fd 60 9a 00 fd 60 e2 04 91 81 e2 04 91 ?? ?? ?? ?? 60 42 05 91 81 42 05 91 ?? ?? ?? ??"}
// TableStateCopyDelegates; segment=.text. Find from Main.cpp:1066.
inline constexpr uintptr_t TableStateCopyDelegates = 0x1894154; // module RVA. @ida {"kind":"manual","review_required":true,"reason":"Two identical callback-assignment functions; verify TableLogic caller xrefs, never pick first match","candidate_anchor":{"kind":"pattern","segment":".text","pattern":"fd 7b be a9 f4 4f 01 a9 fd 03 00 91 f4 03 01 aa f3 03 00 aa ?? ?? ?? ?? 60 c2 00 91 81 c2 00 91 ?? ?? ?? ?? 60 82 01 91 81 82 01 91 ?? ?? ?? ?? 60 42 02 91 81 42 02 91 ?? ?? ?? ?? 60 02 03 91 81 02 03 91 ?? ?? ?? ?? 60 c2 03 91 81 c2 03 91 ?? ?? ?? ?? e0 03 13 aa f4 4f 41 a9 fd 7b c2 a8"}}
// Method_tryOpenNextReward; selector=tryOpenNextReward. Find from NativeAutoQueue.h:126.
inline constexpr uintptr_t Method_tryOpenNextReward = 0x1933BAC; // module RVA. @ida {"kind":"method","selector":"tryOpenNextReward","types":"v16@0:8","window":[[-48,"retrieveNextPendingRewards"],[-24,"shouldSkipReward:"],[0,"tryOpenNextReward"],[24,"setupWithProductInfo:"],[48,"setProductWithId:amount:"]]}
// Method_onClickOpenNextReward; selector=onClickOpenNextReward. Find from NativeAutoQueue.h:126.
inline constexpr uintptr_t Method_onClickOpenNextReward = 0x19347A0; // module RVA. @ida {"kind":"method","selector":"onClickOpenNextReward","types":"v16@0:8","window":[[-48,"setProductWithId:amount:"],[-24,"popNextReward"],[0,"onClickOpenNextReward"],[24,"onOpenAnimationEnd"],[48,"setupOverlayConfig"]]}
// controlsLocalGetPower; selector=getPower. Find from Main.cpp:1076.
inline constexpr uintptr_t controlsLocalGetPower = 0x19585E0; // module RVA. @ida {"kind":"method","selector":"getPower","types":"d16@0:8","window":[[-48,"ccTouchesEnded:"],[-24,"ccTouchesCancelled:"],[0,"getPower"],[24,"getAngle"],[48,"getDrawableCenter"]]}
// controlsLocalGetAngle; selector=getAngle. Find from Main.cpp:1077.
inline constexpr uintptr_t controlsLocalGetAngle = 0x19586A4; // module RVA. @ida {"kind":"method","selector":"getAngle","types":"d16@0:8","window":[[-48,"ccTouchesCancelled:"],[-24,"getPower"],[0,"getAngle"],[24,"getDrawableCenter"],[48,"canDraw"]]}
// controlsLocalHasPower; selector=hasEnoughPower. Find from Main.cpp:1078.
inline constexpr uintptr_t controlsLocalHasPower = 0x19587D0; // module RVA. @ida {"kind":"method","selector":"hasEnoughPower","types":"c16@0:8","window":[[-48,"angleWithXAxis:"],[-24,"reset"],[0,"hasEnoughPower"],[24,"touchesCancelled:currentNumTouches:"],[48,"touchesBegan:currentNumTouches:"]]}
// AutoplayAimAngleInterpolate; selector=interpolateAimAngle:. Find from HumanAim.h:42.
inline constexpr uintptr_t AutoplayAimAngleInterpolate = 0x19589A0;
// AutoplayReleaseDamping; selector=computeReleaseDamping:. Find from ShotSafety.h:58.
inline constexpr uintptr_t AutoplayReleaseDamping = 0x1958AC0;
// discSetPosition; reason=No unique symbolic/selector/function anchor. Find from Main.cpp:1092.
inline constexpr uintptr_t discSetPosition = 0x196534C; // module RVA. @ida {"kind":"manual","reason":"No unique symbolic/selector/function anchor"}
// teamHasPuck; segment=.text. Find from Main.cpp:1089.
inline constexpr uintptr_t teamHasPuck = 0x19D5B54; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"0a 8c 44 f8 e8 03 00 aa ?? ?? ?? ?? e9 03 08 aa 4b 1d 40 b9 7f 01 01 6b eb a7 9f 1a 29 b1 8a 9a 4a 59 6b f8 ?? ?? ?? ?? 3f 01 00 eb ?? ?? ?? ?? 28 1d 40 b9 1f 01 01 6b 08 c0 89 9a 1f 01 00 eb e0 07 9f 1a c0 03 5f d6"}
// playerIndex; reason=No unique symbolic/selector/function anchor. Find from Main.cpp:1088.
inline constexpr uintptr_t playerIndex = 0x19D6390; // module RVA. @ida {"kind":"manual","reason":"No unique symbolic/selector/function anchor"}
// Method_backButtonCallback; selector=backButtonCallback. Find from NativeAutoQueue.h:229.
inline constexpr uintptr_t Method_backButtonCallback = 0x19DCF94; // module RVA. @ida {"kind":"method","selector":"backButtonCallback","types":"v16@0:8","window":[[-48,"enterStateTurnShotAnimate"],[-24,"bannerAnimationForResult:withCallback:"],[0,"backButtonCallback"],[24,"refreshScoreboardButton"],[48,"target"]]}
// Method_startProgressWithTimeLeft_totalTime; selector=startProgressWithTimeLeft:totalTime:. Find from NativeTurnClock.h:21.
inline constexpr uintptr_t Method_startProgressWithTimeLeft_totalTime = 0x19E4E80; // module RVA. @ida {"kind":"method","selector":"startProgressWithTimeLeft:totalTime:","types":"v24@0:8f16f20","window":[[-48,"bumpAvatar"],[-24,"bumpNode:originalScale:"],[0,"startProgressWithTimeLeft:totalTime:"],[24,"continueProgressWithTimeLeft:totalTime:"],[48,"onAppActive"]]}
// AutoplayEvaluationRadius; selector=evaluateCandidateRadius:. Find from PuckRules.h:36.
inline constexpr uintptr_t AutoplayEvaluationRadius = 0x1A0DD50;
// Method_startProgressWithTimeLeft_totalTime_19C91F4; selector=startProgressWithTimeLeft:totalTime:. Find from NativeTurnClock.h:24.
inline constexpr uintptr_t Method_startProgressWithTimeLeft_totalTime_19C91F4 = 0x1A219B8; // module RVA. @ida {"kind":"method","selector":"startProgressWithTimeLeft:totalTime:","types":"v24@0:8f16f20","window":[[-48,"cleanPictureContainer"],[-24,"setupProgressTimer"],[0,"startProgressWithTimeLeft:totalTime:"],[24,"startTimerWithTimeRemaining:totalTime:"],[48,"pauseProgressTimer"]]}
// Method_backButtonCallbackImpl; selector=backButtonCallbackImpl. Find from NativeAutoQueue.h:238, NativeAutoQueue.h:252.
inline constexpr uintptr_t Method_backButtonCallbackImpl = 0x1A3CA68; // module RVA. @ida {"kind":"method","selector":"backButtonCallbackImpl","types":"v16@0:8","window":[[-48,"getFirstDayOfCurrentCalendar"],[-24,"getCurrentAmountDaysShown:"],[0,"backButtonCallbackImpl"],[24,"backButtonCallback"],[48,"setupOverlayConfig"]]}
// AutoplayPocketDistanceMetric; selector=computePocketThreshold:. Find from PotSearch.h:84.
inline constexpr uintptr_t AutoplayPocketDistanceMetric = 0x1A53780;
// Method_resumeTurn; selector=resumeTurn:. Find from NativeTurnClock.h:16, NativeTurnClock.h:41.
inline constexpr uintptr_t Method_resumeTurn = 0x1A77C54; // module RVA. @ida {"kind":"method","selector":"resumeTurn:","types":"v20@0:8f16","window":[[-48,"onExit"],[-24,"beginTurn"],[0,"resumeTurn:"],[24,"pauseTurn"],[48,"endTurn"]]}
// Method_resumeTurn_1A1CA84; selector=resumeTurn:. Find from NativeTurnClock.h:43.
inline constexpr uintptr_t Method_resumeTurn_1A1CA84 = 0x1A79688; // module RVA. @ida {"kind":"method","selector":"resumeTurn:","types":"v20@0:8f16","window":[[-48,"addPlayer:zOrder:"],[-24,"beginTurn"],[0,"resumeTurn:"],[24,"pauseTurn"],[48,"endTurn"]]}
// HomePlayCarromCallback; selector=playCarromCallback. Find from NativeAutoQueue.h:286.
inline constexpr uintptr_t HomePlayCarromCallback = 0x1A8C240; // module RVA. @ida {"kind":"method","selector":"playCarromCallback","types":"v16@0:8","window":[[-48,"leave"],[-24,"finishLeave"],[0,"playCarromCallback"],[24,"playDiscPoolCallback"],[48,"playPointCarrom"]]}
// HomePlayDiscPoolCallback; selector=playDiscPoolCallback. Find from NativeAutoQueue.h:286.
inline constexpr uintptr_t HomePlayDiscPoolCallback = 0x1A8C280; // module RVA. @ida {"kind":"method","selector":"playDiscPoolCallback","types":"v16@0:8","window":[[-48,"finishLeave"],[-24,"playCarromCallback"],[0,"playDiscPoolCallback"],[24,"playPointCarrom"],[48,"playAnyGameModeCallback"]]}
// HomeSelectFreestyle; selector=playPointCarrom. Find from NativeAutoQueue.h:286.
inline constexpr uintptr_t HomeSelectFreestyle = 0x1A8C2C0; // module RVA. @ida {"kind":"method","selector":"playPointCarrom","types":"v16@0:8","window":[[-48,"playCarromCallback"],[-24,"playDiscPoolCallback"],[0,"playPointCarrom"],[24,"playAnyGameModeCallback"],[48,"playTrialCallback"]]}
// Method_getBackButtonOverlayNode; selector=getBackButtonOverlayNode. Find from NativeAutoQueue.h:117, NativeAutoQueue.h:118.
inline constexpr uintptr_t Method_getBackButtonOverlayNode = 0x1ACD8B8; // module RVA. @ida {"kind":"method","selector":"getBackButtonOverlayNode","types":"@16@0:8","window":[[-48,"finishEnter"],[-24,"playBonusEnterAnimation"],[0,"getBackButtonOverlayNode"],[24,"collectCallback"],[48,"exit"]]}
// Method_backButtonCallbackImpl_1A718A4; selector=backButtonCallbackImpl. Find from NativeAutoQueue.h:116, NativeAutoQueue.h:119.
inline constexpr uintptr_t Method_backButtonCallbackImpl_1A718A4 = 0x1ACE174; // module RVA. @ida {"kind":"method","selector":"backButtonCallbackImpl","types":"v16@0:8","window":[[-48,"collectCallback"],[-24,"exit"],[0,"backButtonCallbackImpl"],[24,"enterAnimation"],[48,"leaveAnimation"]]}
// TableStateConstruct; segment=.text. Find from Main.cpp:1064.
inline constexpr uintptr_t TableStateConstruct = 0x1AEE04C; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"fd 7b bc a9 f8 5f 01 a9 f6 57 02 a9 f4 4f 03 a9 fd 03 00 91 ?? ?? ?? ?? ?? ?? ?? ?? f4 03 00 aa 08 ad 42 f9 29 b1 42 f9 ea 03 00 aa 00 e4 00 6f ?? ?? ?? ?? ?? ?? ?? ?? b5 3a 2c 91 08 41 00 91 29 41 00 91 88 0e 01 f8 ?? ?? ?? ?? 49 0d 04 f8 ?? ?? ?? ?? 08 b9 42 f9 29 b5 42 f9 0a 30 00 f9"}
// TableStateDestroy; segment=.text. Find from Main.cpp:1067.
inline constexpr uintptr_t TableStateDestroy = 0x1AEE288; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"fd 7b be a9 f4 4f 01 a9 fd 03 00 91 f3 03 00 aa 00 08 41 f9 ?? ?? ?? ?? 60 0e 01 f9 ?? ?? ?? ?? 60 fe 40 f9 ?? ?? ?? ?? 60 02 01 f9 ?? ?? ?? ?? 68 22 47 39 ?? ?? ?? ?? 60 ee 40 f9 ?? ?? ?? ?? 60 ce 40 f9 ?? ?? ?? ?? 60 d2 00 f9 ?? ?? ?? ?? 61 c6 40 f9 60 02 06 91 ?? ?? ?? ?? 61 ba 40 f9"}
// getStrikerPhysics; segment=.text. Find from Main.cpp:1059.
inline constexpr uintptr_t getStrikerPhysics = 0x1AEF148; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"ff c3 00 d1 fd 7b 01 a9 f3 13 00 f9 fd 43 00 91 53 d0 3b d5 68 16 40 f9 e8 07 00 f9 08 b8 40 f9 e1 07 00 b9 ?? ?? ?? ?? 09 c0 05 91 ea 03 09 aa 0b 21 40 b9 7f 01 01 6b eb a7 9f 1a 4a b1 88 9a 08 59 6b f8 ?? ?? ?? ?? 5f 01 09 eb ?? ?? ?? ?? 48 21 40 b9 1f 01 01 6b ?? ?? ?? ?? e0 03 1f aa"}
// getPuckPhysics; segment=.text. Find from Main.cpp:1058.
inline constexpr uintptr_t getPuckPhysics = 0x1AEF230; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"ff c3 00 d1 fd 7b 01 a9 f3 13 00 f9 fd 43 00 91 53 d0 3b d5 68 16 40 f9 e8 07 00 f9 08 c4 40 f9 e1 07 00 b9 ?? ?? ?? ?? 09 20 06 91 ea 03 09 aa 0b 21 40 b9 7f 01 01 6b eb a7 9f 1a 4a b1 88 9a 08 59 6b f8 ?? ?? ?? ?? 5f 01 09 eb ?? ?? ?? ?? 48 21 40 b9 1f 01 01 6b ?? ?? ?? ?? e0 03 1f aa"}
// physicsSetSound; segment=.text. Find from Main.cpp:1062.
inline constexpr uintptr_t physicsSetSound = 0x1AEF424; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"fd 7b bd a9 f6 57 01 a9 f4 4f 02 a9 fd 03 00 91 16 b4 40 f9 15 c0 05 91 f3 03 01 2a f4 03 00 aa 01 c0 08 39 df 02 15 eb ?? ?? ?? ?? c0 c2 00 91 61 02 00 12 ?? ?? ?? ?? c9 06 40 f9 ?? ?? ?? ?? e8 03 09 aa 29 01 40 f9 ?? ?? ?? ?? ?? ?? ?? ?? c8 0a 40 f9 09 01 40 f9 3f 01 16 eb f6 03 08 aa"}
// physicsStep; segment=.text. Find from Main.cpp:1061.
inline constexpr uintptr_t physicsStep = 0x1AEFED8; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"ff c3 05 d1 ec 73 00 fd eb 2b 0f 6d e9 23 10 6d fd 7b 11 a9 fc 6f 12 a9 fa 67 13 a9 f8 5f 14 a9 f6 57 15 a9 f4 4f 16 a9 fd 43 04 91 54 d0 3b d5 08 40 60 1e f3 03 00 aa 88 16 40 f9 a8 83 1c f8 08 2c 42 b9 ?? ?? ?? ?? 08 05 00 51 68 2e 02 b9 ?? ?? ?? ?? 00 00 40 f9 ?? ?? ?? ?? 08 08 68 1e"}
// physicsTakeShot; segment=.text. Find from Main.cpp:1060.
inline constexpr uintptr_t physicsTakeShot = 0x1AF09F0; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"ea 0f 1c fc e9 a3 00 6d fd fb 01 a9 f5 17 00 f9 f4 4f 03 a9 fd 63 00 91 28 40 60 1e 09 40 60 1e f3 03 00 aa ?? ?? ?? ?? ?? ?? ?? ?? 68 c2 48 39 f4 03 00 aa ?? ?? ?? ?? ?? ?? ?? ?? 20 41 62 1e ?? ?? ?? ?? 0a 10 6e 1e 20 21 6a 1e ?? ?? ?? ?? 2a 41 60 1e 28 21 60 1e ?? ?? ?? ?? 0a e4 00 2f"}
// pointToTableSpace; selector=pointToTableSpace:. Find from Main.cpp:1083.
inline constexpr uintptr_t pointToTableSpace = 0x1AF5A40; // module RVA. @ida {"kind":"method","selector":"pointToTableSpace:","types":"{MCPoint=dd}32@0:8{CGPoint=dd}16","window":[[-48,"applyVisualRotationPoint:"],[-24,"applyBaselineOffset:baselineId:"],[0,"pointToTableSpace:"],[24,"tableSpaceToPoint:"],[48,"addPuck:puckId:position:"]]}
// tableSpaceToPoint; selector=tableSpaceToPoint:. Find from Main.cpp:1079.
inline constexpr uintptr_t tableSpaceToPoint = 0x1AF5AB8; // module RVA. @ida {"kind":"method","selector":"tableSpaceToPoint:","types":"{CGPoint=dd}32@0:8{MCPoint=dd}16","window":[[-48,"applyBaselineOffset:baselineId:"],[-24,"pointToTableSpace:"],[0,"tableSpaceToPoint:"],[24,"addPuck:puckId:position:"],[48,"addPuck:puckId:position:points:"]]}
// Hook_TableNode_update; selector=update:. Find from Main.cpp:1104.
inline constexpr uintptr_t Hook_TableNode_update = 0x1AF62E0; // module RVA. @ida {"kind":"method","selector":"update:","types":"v24@0:8d16","window":[[-48,"soundEnabled:"],[-24,"skipToAnimationEnd"],[0,"update:"],[24,"takeShot:power:angle:"],[48,"findBestFitForStriker:projectedPoint:baselineId:"]]}
// forceStrikerPosition; selector=forceStrikerPosition:position:. Find from Main.cpp:1086.
inline constexpr uintptr_t forceStrikerPosition = 0x1AF7C50; // module RVA. @ida {"kind":"method","selector":"forceStrikerPosition:position:","types":"v36@0:8i16{MCPoint=dd}20","window":[[-48,"moveStrikerToPosition:position:maxDelay:minTime:maxTime:endCallback:"],[-24,"forcePuckPosition:position:"],[0,"forceStrikerPosition:position:"],[24,"forceMoveAnimationEndedCall"],[48,"moveStrikerToPositionSmooth:position:remote:"]]}
// AutoplayStrikerPositionStep; selector=calculateStrikerStep:. Find from HumanAim.h:64.
inline constexpr uintptr_t AutoplayStrikerPositionStep = 0x1AF7C80;
// controlsHaveEnoughPower; selector=controlsHaveEnoughPower:. Find from Main.cpp:1073.
inline constexpr uintptr_t controlsHaveEnoughPower = 0x1AF7D48; // module RVA. @ida {"kind":"method","selector":"controlsHaveEnoughPower:","types":"B20@0:8i16","window":[[-48,"getStrikerPosition:"],[-24,"pickPuckAtPosition:"],[0,"controlsHaveEnoughPower:"],[24,"controlsGetAngle:"],[48,"getPuckState:"]]}
// controlsGetAngle; selector=controlsGetAngle:. Find from Main.cpp:1074.
inline constexpr uintptr_t controlsGetAngle = 0x1AF7E68; // module RVA. @ida {"kind":"method","selector":"controlsGetAngle:","types":"d20@0:8i16","window":[[-48,"pickPuckAtPosition:"],[-24,"controlsHaveEnoughPower:"],[0,"controlsGetAngle:"],[24,"getPuckState:"],[48,"physicsAnimating"]]}
// isLocalControlEnabled; reason=No unique symbolic/selector/function anchor. Find from Main.cpp:1084.
inline constexpr uintptr_t isLocalControlEnabled = 0x1AF8D74; // module RVA. @ida {"kind":"manual","reason":"No unique symbolic/selector/function anchor"}
// controlsForStriker; selector=controlsForStriker:. Find from Main.cpp:1075.
inline constexpr uintptr_t controlsForStriker = 0x1AF93B8; // module RVA. @ida {"kind":"method","selector":"controlsForStriker:","types":"@20@0:8i16","window":[[-48,"ccTouchesEnded:"],[-24,"ccTouchesCancelled:"],[0,"controlsForStriker:"],[24,"originalVisualRotation"],[48,".cxx_destruct"]]}
// Method_itemPressed; selector=itemPressed. Find from NativeAutoQueue.h:336, NativeAutoQueue.h:340.
inline constexpr uintptr_t Method_itemPressed = 0x1B0123C; // module RVA. @ida {"kind":"method","selector":"itemPressed","types":"B16@0:8","window":[[-48,"onFocusEnter"],[-24,"onFocusLeave"],[0,"itemPressed"],[24,"enterLobbyTier"],[48,"tryEnterTierWithAd"]]}
// Hook_AdsManager_isForcedBreak; segment=.text. Find from Main.cpp:1111.
inline constexpr uintptr_t Hook_AdsManager_isForcedBreak = 0x1B6F6EC; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"fd 7b be a9 f3 0b 00 f9 fd 03 00 91 f3 03 00 aa ?? ?? ?? ?? ?? ?? ?? ?? e0 03 13 aa ea b6 8d d2 08 a4 cb a9 6a db b6 f2 aa 6d db f2 29 01 08 cb ca b6 ed f2 29 fd 43 93 2a 7d 0a 9b 09 00 58 f8 29 01 40 b9 5f 01 09 eb ?? ?? ?? ?? 0a 07 80 52 28 21 aa 9b 69 9a 41 39 08 29 40 39 1f 01 00 71"}
// Hook_AdsManager_canShowInterstitial; segment=.text. Find from Main.cpp:1110.
inline constexpr uintptr_t Hook_AdsManager_canShowInterstitial = 0x1B70EC8; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"fd 7b be a9 f4 4f 01 a9 fd 03 00 91 f3 03 00 aa 00 6c 40 f9 08 00 40 f9 08 29 40 f9 00 01 3f d6 f4 03 00 2a ?? ?? ?? ?? e0 03 13 aa ?? ?? ?? ?? e0 03 13 aa ?? ?? ?? ?? 88 02 00 0a 00 01 00 12 f4 4f 41 a9 fd 7b c2 a8 c0 03 5f d6"}
// Hook_AdsManager_showInterstitial; segment=.text. Find from Main.cpp:1109.
inline constexpr uintptr_t Hook_AdsManager_showInterstitial = 0x1B70F14; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"ff 43 01 d1 fd 7b 02 a9 f5 1b 00 f9 f4 4f 04 a9 fd 83 00 91 55 d0 3b d5 ?? ?? ?? ?? 94 32 39 91 a8 16 40 f9 f3 03 00 aa e0 03 14 aa 81 04 80 52 a8 83 1f f8 ?? ?? ?? ?? e2 03 00 aa e0 03 00 91 e1 03 14 aa ?? ?? ?? ?? e0 03 13 aa ?? ?? ?? ?? ?? ?? ?? ?? 60 6e 40 f9 08 00 40 f9 08 25 40 f9"}
// Method_setupWithTimeRemaining_totalTime; selector=setupWithTimeRemaining:totalTime:. Find from NativeTurnClock.h:26.
inline constexpr uintptr_t Method_setupWithTimeRemaining_totalTime = 0x1BCCA98; // module RVA. @ida {"kind":"method","selector":"setupWithTimeRemaining:totalTime:","types":"v24@0:8f16f20","window":[[-48,"didLoadFromCCBAfterChildren"],[-24,"setupEndCallback:"],[0,"setupWithTimeRemaining:totalTime:"],[24,"setupWithTotalTime:"],[48,"setupDynamicFillColorWithNumberOfZones:"]]}
// Method_isPaused; selector=isPaused. Find from NativeTurnClock.h:31.
inline constexpr uintptr_t Method_isPaused = 0x1BCCED4; // module RVA. @ida {"kind":"method","selector":"isPaused","types":"B16@0:8","window":[[-48,"update:"],[-24,"resetTimer"],[0,"isPaused"],[24,"pause"],[48,"fadeOut"]]}
// Method_tryOpenNextReward_1B71838; selector=tryOpenNextReward. Find from NativeAutoQueue.h:133.
inline constexpr uintptr_t Method_tryOpenNextReward_1B71838 = 0x1BCE574; // module RVA. @ida {"kind":"method","selector":"tryOpenNextReward","types":"v16@0:8","window":[[-48,"finishEnter"],[-24,"enterFromStack"],[0,"tryOpenNextReward"],[24,"setupWithProductInfo:"],[48,"setProductWithId:amount:"]]}
// Method_onClickOpenNextReward_1B724B4; selector=onClickOpenNextReward. Find from NativeAutoQueue.h:133.
inline constexpr uintptr_t Method_onClickOpenNextReward_1B724B4 = 0x1BCF1F0; // module RVA. @ida {"kind":"method","selector":"onClickOpenNextReward","types":"v16@0:8","window":[[-48,"setupWithProductInfo:"],[-24,"setProductWithId:amount:"],[0,"onClickOpenNextReward"],[24,"continueToNextReward"],[48,"leaveState"]]}
// Method_continueToNextReward; selector=continueToNextReward. Find from NativeAutoQueue.h:132.
inline constexpr uintptr_t Method_continueToNextReward = 0x1BCF228; // module RVA. @ida {"kind":"method","selector":"continueToNextReward","types":"v16@0:8","window":[[-48,"setProductWithId:amount:"],[-24,"onClickOpenNextReward"],[0,"continueToNextReward"],[24,"leaveState"],[48,"backButtonCallbackImpl"]]}
// Method_backButtonCallbackImpl_1BA2050; selector=backButtonCallbackImpl. Find from NativeAutoQueue.h:238, NativeAutoQueue.h:251.
inline constexpr uintptr_t Method_backButtonCallbackImpl_1BA2050 = 0x1BFEB8C; // module RVA. @ida {"kind":"method","selector":"backButtonCallbackImpl","types":"v16@0:8","window":[[-48,"wasEventOpened"],[-24,"showRulesHint"],[0,"backButtonCallbackImpl"],[24,"setupOverlayConfig"],[48,"onExit"]]}
// GameManagerShared; segment=.text. Find from NativeAutoQueue.h:97.
inline constexpr uintptr_t GameManagerShared = 0x1CDE42C; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"fd 7b be a9 f4 4f 01 a9 fd 03 00 91 ?? ?? ?? ?? 08 81 1d 91 ?? ?? ?? ?? 08 fd df 08 ?? ?? ?? ?? 60 ae 43 f9 f4 4f 41 a9 fd 7b c2 a8 c0 03 5f d6 ?? ?? ?? ?? 00 80 1d 91 ?? ?? ?? ?? ?? ?? ?? ?? 00 22 80 52 ?? ?? ?? ?? f4 03 00 aa ?? ?? ?? ?? ?? ?? ?? ?? 00 80 1d 91 74 ae 03 f9 ?? ?? ?? ??"}
// NativeAutoQueue_Address; reason=No unique symbolic/selector/function anchor. Find from NativeAutoQueue.h:318.
inline constexpr uintptr_t NativeAutoQueue_Address = 0x1D31D34; // module RVA. @ida {"kind":"manual","reason":"No unique symbolic/selector/function anchor"}
// Method_backButtonCallback_1D3A718; selector=backButtonCallback. Find from NativeAutoQueue.h:139, NativeAutoQueue.h:145.
inline constexpr uintptr_t Method_backButtonCallback_1D3A718 = 0x1D994D8; // module RVA. @ida {"kind":"method","selector":"backButtonCallback","types":"v16@0:8","window":[[-48,"enter"],[-24,"leave"],[0,"backButtonCallback"],[24,"backButtonCallbackImpl"],[48,"purchaseButtonPressed"]]}
// NativeAutoQueue_Address_1D3AF44; reason=No unique symbolic/selector/function anchor. Find from NativeAutoQueue.h:140, NativeAutoQueue.h:146.
inline constexpr uintptr_t NativeAutoQueue_Address_1D3AF44 = 0x1D99D04; // module RVA. @ida {"kind":"manual","reason":"No unique symbolic/selector/function anchor"}
// Method_isBackButtonVisible; selector=isBackButtonVisible. Find from NativeAutoQueue.h:80.
inline constexpr uintptr_t Method_isBackButtonVisible = 0x1DA763C; // module RVA. @ida {"kind":"method","selector":"isBackButtonVisible","types":"c16@0:8","window":[[-48,"setBackButtonVisibility:"],[-24,"setBackButtonEnabled:"],[0,"isBackButtonVisible"],[24,"setBackButtonTarget:andSelector:"],[48,"backButtonCallback"]]}
// Method_getBackButtonOverlayNode_1D59F50; selector=getBackButtonOverlayNode. Find from NativeAutoQueue.h:272, NativeAutoQueue.h:273.
inline constexpr uintptr_t Method_getBackButtonOverlayNode_1D59F50 = 0x1DB93A0; // module RVA. @ida {"kind":"method","selector":"getBackButtonOverlayNode","types":"@16@0:8","window":[[-48,"onAnimatedEventBadgeStreamPoll:"],[-24,"setupMatchScore"],[0,"getBackButtonOverlayNode"],[24,"startMatchEnding"],[48,"showRewardList"]]}
// Method_backButtonCallbackImpl_1D5EBD0; selector=backButtonCallbackImpl. Find from NativeAutoQueue.h:271, NativeAutoQueue.h:277.
inline constexpr uintptr_t Method_backButtonCallbackImpl_1D5EBD0 = 0x1DBE008; // module RVA. @ida {"kind":"method","selector":"backButtonCallbackImpl","types":"v16@0:8","window":[[-48,"chatMessageReceived:"],[-24,"tryShowBottomButtons"],[0,"backButtonCallbackImpl"],[24,"setupOverlayConfig"],[48,".cxx_destruct"]]}
// Method_backButtonCallbackImpl_1D61278; selector=backButtonCallbackImpl. Find from NativeAutoQueue.h:149.
inline constexpr uintptr_t Method_backButtonCallbackImpl_1D61278 = 0x1DC06B4; // module RVA. @ida {"kind":"method","selector":"backButtonCallbackImpl","types":"v16@0:8","window":[[-48,"leave"],[-24,"leaveAnimation"],[0,"backButtonCallbackImpl"],[24,"onMoveAnimationStart"],[48,"enterAnimationMove"]]}
// Method_backButtonCallbackImpl_1D64454; selector=backButtonCallbackImpl. Find from NativeAutoQueue.h:201.
inline constexpr uintptr_t Method_backButtonCallbackImpl_1D64454 = 0x1DC38C0; // module RVA. @ida {"kind":"method","selector":"backButtonCallbackImpl","types":"v16@0:8","window":[[-48,"leaveAnimationMove"],[-24,"setupOverlayConfig"],[0,"backButtonCallbackImpl"],[24,"backButtonCallback"],[48,"updatePopupWithOfferId:"]]}
// Method_backButtonCallbackImpl_1D66700; selector=backButtonCallbackImpl. Find from NativeAutoQueue.h:221, NativeAutoQueue.h:241.
inline constexpr uintptr_t Method_backButtonCallbackImpl_1D66700 = 0x1DC5BE0; // module RVA. @ida {"kind":"method","selector":"backButtonCallbackImpl","types":"v16@0:8","window":[[-48,"leave"],[-24,"update:"],[0,"backButtonCallbackImpl"],[24,"setupOverlayConfig"]]}
// MenuManagerShared; segment=.text. Find from NativeAutoQueue.h:169.
inline constexpr uintptr_t MenuManagerShared = 0x1DC66A4; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"fd 7b be a9 f4 4f 01 a9 fd 03 00 91 ?? ?? ?? ?? 08 c1 0e 91 ?? ?? ?? ?? 08 fd df 08 ?? ?? ?? ?? 60 d6 41 f9 f4 4f 41 a9 fd 7b c2 a8 c0 03 5f d6 ?? ?? ?? ?? 00 c0 0e 91 ?? ?? ?? ?? ?? ?? ?? ?? 00 26 80 52 ?? ?? ?? ?? f4 03 00 aa ?? ?? ?? ?? ?? ?? ?? ?? 00 c0 0e 91 74 d6 01 f9 ?? ?? ?? ??"}
// MenuManagerCurrentState; reason=No unique symbolic/selector/function anchor. Find from NativeAutoQueue.h:172, NativeAutoQueue.h:187.
inline constexpr uintptr_t MenuManagerCurrentState = 0x1DC77E8; // module RVA. @ida {"kind":"manual","reason":"No unique symbolic/selector/function anchor"}
// MenuManagerContainsState; segment=.text. Find from NativeAutoQueue.h:173.
inline constexpr uintptr_t MenuManagerContainsState = 0x1DC7844; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"09 20 41 a9 1f 01 09 eb ?? ?? ?? ?? 0a a0 42 a9 4b fd 4a d3 0c 01 0a 8b 4a 25 40 92 8d fd 47 d3 28 0d 0b 8b ab d5 7d 92 0d 01 40 f9 29 69 6b f8 8b 25 40 92 aa 09 0a 8b 29 09 0b 8b 5f 01 09 eb ?? ?? ?? ?? 4b 01 40 b9 7f 01 01 6b e0 17 9f 1a ?? ?? ?? ?? 0b 01 40 f9 4a 11 00 91 4b 01 0b cb"}
// MenuManagerEnterState; segment=.text. Find from NativeAutoQueue.h:266.
inline constexpr uintptr_t MenuManagerEnterState = 0x1DC83D4; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"ff 83 01 d1 fd 7b 02 a9 f7 1b 00 f9 f6 57 04 a9 f4 4f 05 a9 fd 83 00 91 57 d0 3b d5 f5 03 02 2a f4 03 01 2a e8 16 40 f9 f3 03 00 aa 3f 4c 00 71 a8 83 1f f8 ?? ?? ?? ?? 28 00 80 52 68 a6 01 39 68 a2 41 39 ?? ?? ?? ?? a8 02 00 12 60 e2 00 91 e1 33 00 91 ff d3 01 29 e8 53 00 39 ?? ?? ?? ??"}
// MenuManagerGetStateEntry; segment=.text. Find from NativeAutoQueue.h:180.
inline constexpr uintptr_t MenuManagerGetStateEntry = 0x1DCAB14; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"fd 7b bc a9 f7 0b 00 f9 f6 57 02 a9 f4 4f 03 a9 fd 03 00 91 f3 03 00 aa ?? ?? ?? ?? 00 60 33 91 f4 03 01 2a ?? ?? ?? ?? ?? ?? ?? ?? d6 82 20 91 f5 03 00 aa e1 03 16 aa ?? ?? ?? ?? e8 03 00 aa"}
// MenuManagerGoHome; segment=.text. Find from NativeAutoQueue.h:247.
inline constexpr uintptr_t MenuManagerGoHome = 0x1DCD568; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"fd 7b be a9 f4 4f 01 a9 fd 03 00 91 08 14 40 f9 0a 08 40 f9 09 fd 47 d3 08 25 40 92 29 d5 7d 92 49 69 69 f8 21 79 68 b8 ?? ?? ?? ?? ?? ?? ?? ?? 94 c2 15 91 f3 03 00 aa e1 03 14 aa ?? ?? ?? ?? e8 03 00 aa e0 03 13 aa e1 03 14 aa 00 01 3f d6 ?? ?? ?? ?? ?? ?? ?? ?? 94 02 15 91 f3 03 00 aa"}
// Method_hasInputBlocker; selector=hasInputBlocker. Find from NativeAutoQueue.h:223, NativeAutoQueue.h:239.
inline constexpr uintptr_t Method_hasInputBlocker = 0x1DD1F88; // module RVA. @ida {"kind":"method","selector":"hasInputBlocker","types":"B16@0:8","window":[[-48,"enableInput"],[-24,"disableInput"],[0,"hasInputBlocker"],[24,"destroy"],[48,"backButtonCallbackImpl"]]}
// Method_backButtonCallbackImpl_1D72AA8; selector=backButtonCallbackImpl. Find from NativeAutoQueue.h:241.
inline constexpr uintptr_t Method_backButtonCallbackImpl_1D72AA8 = 0x1DD1F9C; // module RVA. @ida {"kind":"method","selector":"backButtonCallbackImpl","types":"v16@0:8","window":[[-48,"hasInputBlocker"],[-24,"destroy"],[0,"backButtonCallbackImpl"],[24,"getAvailableSize"],[48,"getAvailableAreaOffset"]]}
// Method_backButtonCallbackImpl_1D744EC; selector=backButtonCallbackImpl. Find from NativeAutoQueue.h:253.
inline constexpr uintptr_t Method_backButtonCallbackImpl_1D744EC = 0x1DD3A34; // module RVA. @ida {"kind":"method","selector":"backButtonCallbackImpl","types":"v16@0:8","window":[[-48,"enableInput"],[-24,"disableInput"],[0,"backButtonCallbackImpl"],[24,"enter"],[48,"finishEnter"]]}
// Method_backButtonCallback_1DF41F0; selector=backButtonCallback. Find from NativeAutoQueue.h:64, NativeAutoQueue.h:215.
inline constexpr uintptr_t Method_backButtonCallback_1DF41F0 = 0x1E5447C; // module RVA. @ida {"kind":"method","selector":"backButtonCallback","types":"v16@0:8","window":[[-48,"setVisible:"],[-24,"onInitError"],[0,"backButtonCallback"],[24,"inShop"],[48,"inEventsLobby"]]}
// Method_isLocked; selector=isLocked. Find from NativeAutoQueue.h:321, NativeAutoQueue.h:329.
inline constexpr uintptr_t Method_isLocked = 0x1F290C8; // module RVA. @ida {"kind":"method","selector":"isLocked","types":"c16@0:8","window":[[-48,"enableInput"],[-24,"isShowingRules"],[0,"isLocked"],[24,"updateLayout"],[48,"showRulesLayout:"]]}
// Method_itemPressed_1ECC070; selector=itemPressed:. Find from NativeAutoQueue.h:354.
inline constexpr uintptr_t Method_itemPressed_1ECC070 = 0x1F2C6D0; // module RVA. @ida {"kind":"method","selector":"itemPressed:","types":"v24@0:8@16","window":[[-48,"leave"],[-24,"cleanTable"],[0,"itemPressed:"],[24,"showPreviousSlide"],[48,"showNextSlide"]]}
// Method_scrollToTier; selector=scrollToTier:. Find from NativeAutoQueue.h:348.
inline constexpr uintptr_t Method_scrollToTier = 0x1F2CC48; // module RVA. @ida {"kind":"method","selector":"scrollToTier:","types":"v20@0:8i16","window":[[-48,"showNextSlide"],[-24,"getSelectedTierPosition"],[0,"scrollToTier:"],[24,"getTierList"],[48,"getSelectedTierId"]]}
// NativeAutoQueue_Function; segment=.text. Find from NativeAutoQueue.h:309.
inline constexpr uintptr_t NativeAutoQueue_Function = 0x1F51664; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"ff 03 01 d1 fd 7b 02 a9 f4 4f 03 a9 fd 83 00 91 53 d0 3b d5 68 16 40 f9 a8 83 1f f8 ?? ?? ?? ?? 08 81 1e 91 08 fd df 08 ?? ?? ?? ?? ?? ?? ?? ?? 00 c9 43 f9 68 16 40 f9 a9 83 5f f8 1f 01 09 eb ?? ?? ?? ?? f4 4f 43 a9 fd 7b 42 a9 ff 03 01 91 c0 03 5f d6 ?? ?? ?? ?? 00 80 1e 91 ?? ?? ?? ??"}
// NativeAutoQueue_Function_1EF29C8; segment=.text. Find from NativeAutoQueue.h:311, NativeAutoQueue.h:338, NativeAutoQueue.h:351.
inline constexpr uintptr_t NativeAutoQueue_Function_1EF29C8 = 0x1F53114; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"ff 03 01 d1 fd 7b 02 a9 f4 4f 03 a9 fd 83 00 91 54 d0 3b d5 f3 03 00 aa ?? ?? ?? ?? 21 60 2f 91 88 16 40 f9 e0 03 00 91 a8 83 1f f8 ?? ?? ?? ?? e1 03 00 91 e0 03 13 aa ?? ?? ?? ?? e8 03 40 39 f3 03 00 aa ?? ?? ?? ?? e0 0b 40 f9 ?? ?? ?? ?? 88 16 40 f9 a9 83 5f f8 1f 01 09 eb ?? ?? ?? ??"}
// ObjcLookupImplementation; segment=.text. Find from NativeAutoQueue.h:24, NativeTurnClock.h:7.
inline constexpr uintptr_t ObjcLookupImplementation = 0x214E84C; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"?? ?? ?? ?? fd 7b be a9 f4 4f 01 a9 fd 03 00 91 14 00 40 f9 f3 03 01 aa ?? ?? ?? ?? 88 12 40 f9 ?? ?? ?? ?? 1f 01 7f f2 80 02 80 9a ?? ?? ?? ?? e0 03 14 aa e1 03 13 aa f4 4f 41 a9 fd 7b c2 a8 ?? ?? ?? ?? 1f 20 03 d5 ?? ?? ?? ?? c0 03 5f d6 ff c3 02 d1 e0 03 1f aa e2 0f 08 a9 e4 17 09 a9"}
// sharedDirector; selector=sharedDirector. Find from Main.cpp:1085.
inline constexpr uintptr_t sharedDirector = 0x2220E6C; // module RVA. @ida {"kind":"method","selector":"sharedDirector","types":"@16@0:8","window":[[0,"sharedDirector"],[24,"alloc"]]}
// convertToGL; selector=convertToGL:. Find from Main.cpp:1082.
inline constexpr uintptr_t convertToGL = 0x22227C0; // module RVA. @ida {"kind":"method","selector":"convertToGL:","types":"{CGPoint=dd}32@0:8{CGPoint=dd}16","window":[[-48,"setPointBound:"],[-24,"getViewProjectionMatrix"],[0,"convertToGL:"],[24,"convertTouchToGL:"],[48,"convertToUI:"]]}
// nativeViewProjection; segment=.text. Find from Main.cpp:1080.
inline constexpr uintptr_t nativeViewProjection = 0x22228F4; // module RVA. @ida {"kind":"pattern","segment":".text","pattern":"ff c3 02 d1 fd 7b 09 a9 f4 4f 0a a9 fd 43 02 91 54 d0 3b d5 f3 03 00 aa e1 23 01 91 88 16 40 f9 20 e0 82 52 a8 83 1f f8 ?? ?? ?? ?? e1 23 00 91 00 e0 82 52 ?? ?? ?? ?? e1 23 01 91 e2 23 00 91 e0 03 13 aa ?? ?? ?? ?? 88 16 40 f9 a9 83 5f f8 1f 01 09 eb ?? ?? ?? ?? f4 4f 4a a9 fd 7b 49 a9"}
// convertToUI; selector=convertToUI:. Find from Main.cpp:1081.
inline constexpr uintptr_t convertToUI = 0x2222A10; // module RVA. @ida {"kind":"method","selector":"convertToUI:","types":"{CGPoint=dd}32@0:8{CGPoint=dd}16","window":[[-48,"convertToGL:"],[-24,"convertTouchToGL:"],[0,"convertToUI:"],[24,"convertPointToInches:"],[48,"convertInchesToPoint:"]]}
// Method_isTableLocked; selector=isTableLocked. Find from NativeAutoQueue.h:89.
inline constexpr uintptr_t Method_isTableLocked = 0x23AF364; // module RVA. @ida {"kind":"method","selector":"isTableLocked","types":"c16@0:8","window":[[-48,"lockTable"],[-24,"unlockTable"],[0,"isTableLocked"],[24,"performPostDismissEventForPopupAndSystem:"],[48,"postDismissEventForPopup:inSystem:"]]}
// Method_exitButtonCallback; selector=exitButtonCallback. Find from NativeAutoQueue.h:71.
inline constexpr uintptr_t Method_exitButtonCallback = 0x23C4E4C; // module RVA. @ida {"kind":"method","selector":"exitButtonCallback","types":"v16@0:8","window":[[-48,"dealloc"],[-24,"exitButtonCallbackWithMessage"],[0,"exitButtonCallback"],[24,"update:"],[48,"updatePendingInApps:"]]}
// TextEnd; segment=.text. Find from NativeAutoQueue.h:240, NativeMatchContext.h:168.
inline constexpr uintptr_t TextEnd = 0x2753FE4; // module RVA. @ida {"kind":"boundary","segment":".text","edge":"end","delta":0}
// Hook_eglSwapBuffers; symbol=.eglSwapBuffers. Find from Main.cpp:1100.
inline constexpr uintptr_t Hook_eglSwapBuffers = 0x2757F10; // module RVA. @ida {"kind":"symbol","symbol":".eglSwapBuffers","function":true}
// RelroStart; segment=.data.rel.ro. Find from NativeMatchContext.h:68, NativeMatchContext.h:166.
inline constexpr uintptr_t RelroStart = 0x275CF70; // module RVA. @ida {"kind":"boundary","segment":".data.rel.ro","edge":"start","delta":0}
// RelroFirstVtable; segment=.data.rel.ro. Find from NativeMatchContext.h:62.
inline constexpr uintptr_t RelroFirstVtable = 0x275CF78; // module RVA. @ida {"kind":"boundary","segment":".data.rel.ro","edge":"start","delta":8}
// Vtable_ZTI17CarromGameManager; typeinfo=_ZTI17CarromGameManager. Find from NativeAutoQueue.h:100.
inline constexpr uintptr_t Vtable_ZTI17CarromGameManager = 0x275E8D0; // module RVA. @ida {"kind":"vtable","typeinfo":"_ZTI17CarromGameManager"}
// GoldenControllerVtable; typeinfo=_ZTI25MatchControllerGoldenShot. Find from NativeAutoQueue.h:104, NativeGoldenShot.h:30.
inline constexpr uintptr_t GoldenControllerVtable = 0x2775908; // module RVA. @ida {"kind":"vtable","typeinfo":"_ZTI25MatchControllerGoldenShot"}
// LuckyControllerVtable; typeinfo=_ZTIZZN6ModuleI15MatchControllerLb0EE13FactoryHelperI25MatchControllerGoldenShotEC1EPKcbENKUlRKNSt6__ndk112basic_stringIcNS7_11char_traitsIcEENS7_9allocatorIcEEEEE_clESF_E17MakeSharedEnabler. Find from NativeAutoQueue.h:104, NativeGoldenShot.h:30.
inline constexpr uintptr_t LuckyControllerVtable = 0x2775CC0; // module RVA. @ida {"kind":"vtable","typeinfo":"_ZTIZZN6ModuleI15MatchControllerLb0EE13FactoryHelperI25MatchControllerGoldenShotEC1EPKcbENKUlRKNSt6__ndk112basic_stringIcNS7_11char_traitsIcEENS7_9allocatorIcEEEEE_clESF_E17MakeSharedEnabler"}
// AutoplayAimSolverVtable; typeinfo=_ZTI17AutoplayAimSolver. Find from HumanAim.h:112.
inline constexpr uintptr_t AutoplayAimSolverVtable = 0x27762D0;
// AutoplayReleaseSolverVtable; typeinfo=_ZTI21AutoplayReleaseSolver. Find from ShotLifecycle.h:64.
inline constexpr uintptr_t AutoplayReleaseSolverVtable = 0x27763B0;
// TurnBasedAimVtable; typeinfo=_ZTINSt6__ndk110__function6__funcIZN24MatchControllerTurnBased16setupAimControlsERK6PlayerE3$_0NS_9allocatorIS6_EEFviddEEE. Find from NativeMatchContext.h:154.
inline constexpr uintptr_t TurnBasedAimVtable = 0x277AD90; // module RVA. @ida {"kind":"vtable","typeinfo":"_ZTINSt6__ndk110__function6__funcIZN24MatchControllerTurnBased16setupAimControlsERK6PlayerE3$_0NS_9allocatorIS6_EEFviddEEE"}
// TurnBasedReleaseVtable; typeinfo=_ZTINSt6__ndk110__function6__funcIZN24MatchControllerTurnBased16setupAimControlsERK6PlayerE3$_1NS_9allocatorIS6_EEFviddbjEEE. Find from NativeMatchContext.h:58.
inline constexpr uintptr_t TurnBasedReleaseVtable = 0x277AE10; // module RVA. @ida {"kind":"vtable","typeinfo":"_ZTINSt6__ndk110__function6__funcIZN24MatchControllerTurnBased16setupAimControlsERK6PlayerE3$_1NS_9allocatorIS6_EEFviddbjEEE"}
// AutoplayExecutionFlowVtable; typeinfo=_ZTI21AutoplayExecutionFlow. Find from ShotLifecycle.h:98.
inline constexpr uintptr_t AutoplayExecutionFlowVtable = 0x277C4E0;
// SingleInheritanceTypeInfoVtable; typeinfo=_ZTIN10__cxxabiv120__si_class_type_infoE. Find from NativeMatchContext.h:79.
inline constexpr uintptr_t SingleInheritanceTypeInfoVtable = 0x27F9798; // module RVA. @ida {"kind":"vtable","typeinfo":"_ZTIN10__cxxabiv120__si_class_type_infoE"}
// RelroEnd; segment=.data.rel.ro. Find from NativeAutoQueue.h:54, NativeMatchContext.h:62, NativeMatchContext.h:68, NativeMatchContext.h:166.
inline constexpr uintptr_t RelroEnd = 0x27FC388; // module RVA. @ida {"kind":"boundary","segment":".data.rel.ro","edge":"end","delta":0}
// SharedDirectorGot; symbol=_sharedDirector_ptr. Find from Main.cpp:439.
inline constexpr uintptr_t SharedDirectorGot = 0x2813550; // module RVA. @ida {"kind":"symbol","symbol":"_sharedDirector_ptr","function":false}
// Class_CollectionClaimRewardsPopup; class=CollectionClaimRewardsPopup. Find from NativeAutoQueue.h:128.
inline constexpr uintptr_t Class_CollectionClaimRewardsPopup = 0x2880DE0; // module RVA. @ida {"kind":"objc_class","class":"CollectionClaimRewardsPopup","parent":"ClaimRewardsMenu"}
// Class_CollectionShowAwardedRewardsPopup; class=CollectionShowAwardedRewardsPopup. Find from NativeAutoQueue.h:121.
inline constexpr uintptr_t Class_CollectionShowAwardedRewardsPopup = 0x288C660; // module RVA. @ida {"kind":"objc_class","class":"CollectionShowAwardedRewardsPopup","parent":"MenuPopup"}
// Sel_tryOpenNextReward; selector=tryOpenNextReward. Find from NativeAutoQueue.h:126.
inline constexpr uintptr_t Sel_tryOpenNextReward = 0x288C880; // module RVA. @ida {"kind":"selector","selector":"tryOpenNextReward","types":"v16@0:8","window":[[-128,"isAlreadyShowing"],[-112,"leaveState"],[-96,"popNextReward"],[-80,"removeAllChildren"],[-64,"retrieveNextPendingRewards"],[-48,"setupOverlayConfig"],[-32,"stopAllActions"],[-16,"string"],[0,"tryOpenNextReward"],[16,"updateUserData"],[32,"userObject"],[48,"isEqualToString:"],[64,"numberWithBool:"],[80,"objectForKey:"],[96,"runAnimationsForSequenceNamed:"],[112,"setString:"],[128,"setVisible:"]]}
// Class_GameMenuGachaOpenChest; class=GameMenuGachaOpenChest. Find from NativeAutoQueue.h:135.
inline constexpr uintptr_t Class_GameMenuGachaOpenChest = 0x28BBA68; // module RVA. @ida {"kind":"objc_class","class":"GameMenuGachaOpenChest","parent":"MenuGachaOpenChest"}
// Class_GameMenuMatchResults; class=GameMenuMatchResults. Find from NativeAutoQueue.h:268.
inline constexpr uintptr_t Class_GameMenuMatchResults = 0x28BF2A8; // module RVA. @ida {"kind":"objc_class","class":"GameMenuMatchResults","parent":"MenuMatchResults"}
// Class_GameplayGoldenShotView; class=GameplayGoldenShotView. Find from NativeAutoQueue.h:106.
inline constexpr uintptr_t Class_GameplayGoldenShotView = 0x28CF1B0; // module RVA. @ida {"kind":"objc_class","class":"GameplayGoldenShotView","parent":"GameplayView"}
// Sel_isVisible; selector=isVisible. Find from NativeAutoQueue.h:74, NativeAutoQueue.h:110, NativeAutoQueue.h:144.
inline constexpr uintptr_t Sel_isVisible = 0x28D3608; // module RVA. @ida {"kind":"selector","selector":"isVisible","types":"c16@0:8","window":[[-80,"alloc"],[-64,"autorelease"],[-48,"chatButtonCallback"],[-32,"hide"],[-16,"init"],[0,"isVisible"],[16,"setPositionAtParentCenter"],[32,"toggle"],[48,"addChild:"],[64,"adjustTabPosition:"],[80,"menuWithItems:"],[96,"setAnchorPoint:"],[112,"setCascadeColorEnabled:"],[128,"setCascadeOpacityEnabled:"]]}
// AutoplayTargetEntityId; selector=targetEntityId. Find from PotCandidates.h:42.
inline constexpr uintptr_t AutoplayTargetEntityId = 0x28F48A0;
// AutoplayTableBounds; selector=tableBounds. Find from BoardProjection.h:60.
inline constexpr uintptr_t AutoplayTableBounds = 0x291CD80;
// Sel_tableNode; selector=tableNode. Find from NativeGoldenShot.h:35.
inline constexpr uintptr_t Sel_tableNode = 0x291CEC0; // module RVA. @ida {"kind":"selector","selector":"tableNode","types":"@16@0:8","window":[[-128,"getAvailableRings"],[-112,"hud"],[-96,"init"],[-80,"onCustomScoreboardUpdated"],[-64,"onShowingScoreboardPopups"],[-48,"release"],[-32,"sharedDirector"],[-16,"stopAnimations"],[0,"tableNode"],[16,"target"],[32,"touchDispatcher"],[48,"visible"],[64,"watchAd"],[80,"actionWithDuration:"],[96,"addChild:"],[112,"changeToGolden:"],[128,"controlsDisable:"]]}
// Sel_target; selector=target. Find from NativeGoldenShot.h:36.
inline constexpr uintptr_t Sel_target = 0x291CED0; // module RVA. @ida {"kind":"selector","selector":"target","types":"@16@0:8","window":[[-128,"hud"],[-112,"init"],[-96,"onCustomScoreboardUpdated"],[-80,"onShowingScoreboardPopups"],[-64,"release"],[-48,"sharedDirector"],[-32,"stopAnimations"],[-16,"tableNode"],[0,"target"],[16,"touchDispatcher"],[32,"visible"],[48,"watchAd"],[64,"actionWithDuration:"],[80,"addChild:"],[96,"changeToGolden:"],[112,"controlsDisable:"],[128,"enterStateIdleWithActionButtonLayout:"]]}
// Sel_resumeTurn; selector=resumeTurn:. Find from NativeTurnClock.h:16, NativeTurnClock.h:40.
inline constexpr uintptr_t Sel_resumeTurn = 0x291F4B8; // module RVA. @ida {"kind":"selector","selector":"resumeTurn:","types":"v20@0:8f16","window":[[-128,"moveStrikerToPositionSmoothCancel:"],[-112,"onDeactivatePlayer:"],[-96,"onUnresponsivePing:"],[-80,"pointToTableSpace:"],[-64,"preventAutoWinHack:"],[-48,"rebuildPucks:"],[-32,"removePuck:"],[-16,"resetPuckVisual:"],[0,"resumeTurn:"],[16,"setMatchTableState:"],[32,"setPuckInPlay:"],[48,"setPuckPotted:"],[64,"setScore:"],[80,"setStrikerInPlay:"],[96,"setStrikerOffTable:"],[112,"setVisualRotation:"],[128,"showFoulAnimation:"]]}
// Sel_startProgressWithTimeLeft_totalTime; selector=startProgressWithTimeLeft:totalTime:. Find from NativeTurnClock.h:20, NativeTurnClock.h:22.
inline constexpr uintptr_t Sel_startProgressWithTimeLeft_totalTime = 0x2925710; // module RVA. @ida {"kind":"selector","selector":"startProgressWithTimeLeft:totalTime:","types":"v24@0:8f16f20","window":[[-128,"setVisible:"],[-112,"setupWithPlayer:"],[-96,"showTrinket:"],[-80,"unschedule:"],[-64,"nodeGraphFromFile:parameters:"],[-48,"scheduleOnce:delay:"],[-32,"setAvatarInfo:userId:animated:"],[-16,"showChatMessage:position:matchRootNodeWidth:bubbleLayout:"],[0,"startProgressWithTimeLeft:totalTime:"],[16,"startTurn:animation:"],[128,"!"]]}
// Sel_children; selector=children. Find from NativeTurnClock.h:44.
inline constexpr uintptr_t Sel_children = 0x2928160; // module RVA. @ida {"kind":"selector","selector":"children","types":"@16@0:8","window":[[-96,"__ObjC_Protocol_Holder_Ugly_Hack"],[-64,"NSConstantString"],[-16,"beginTurn"],[0,"children"],[16,"deactivate"],[32,"endTurn"],[48,"pauseTurn"],[64,"playerId"],[80,"sharedDirector"],[96,"windowArea"],[112,"resumeTurn:"],[128,"setDebugTag:"]]}
// Class_MenuMain; class=MenuMain. Find from NativeAutoQueue.h:280.
inline constexpr uintptr_t Class_MenuMain = 0x2931160; // module RVA. @ida {"kind":"objc_class","class":"MenuMain","parent":"MenuStateNode"}
// Class_MenuStateGameCarrom; class=MenuStateGameCarrom. Find from NativeAutoQueue.h:221.
inline constexpr uintptr_t Class_MenuStateGameCarrom = 0x29359F8; // module RVA. @ida {"kind":"objc_class","class":"MenuStateGameCarrom","parent":"MenuStateGame"}
// Class_MenuTierSelectorGame; class=MenuTierSelectorGame. Find from NativeAutoQueue.h:290.
inline constexpr uintptr_t Class_MenuTierSelectorGame = 0x2937660; // module RVA. @ida {"kind":"objc_class","class":"MenuTierSelectorGame","parent":"MenuTierSelector"}
// Class_RewardsMultiplierPopup; class=RewardsMultiplierPopup. Find from NativeAutoQueue.h:115.
inline constexpr uintptr_t Class_RewardsMultiplierPopup = 0x29535B0; // module RVA. @ida {"kind":"objc_class","class":"RewardsMultiplierPopup","parent":"MenuPopup"}
// Sel_getBackButtonOverlayNode; selector=getBackButtonOverlayNode. Find from NativeAutoQueue.h:117.
inline constexpr uintptr_t Sel_getBackButtonOverlayNode = 0x2953788; // module RVA. @ida {"kind":"selector","selector":"getBackButtonOverlayNode","types":"@16@0:8","window":[[-96,"UTF8String"],[-80,"collectCallback"],[-64,"dealloc"],[-48,"endPointerAnimation"],[-32,"enter"],[-16,"exit"],[0,"getBackButtonOverlayNode"],[16,"object"],[32,"placementId"],[48,"playBonusEnterAnimation"],[64,"release"],[80,"runPointerAnimation"],[96,"setupOverlayConfig"],[112,"numberWithUnsignedInt:"],[128,"objectForKey:"]]}
// Sel_setupWithTimeRemaining_totalTime; selector=setupWithTimeRemaining:totalTime:. Find from NativeTurnClock.h:26.
inline constexpr uintptr_t Sel_setupWithTimeRemaining_totalTime = 0x29CC768; // module RVA. @ida {"kind":"selector","selector":"setupWithTimeRemaining:totalTime:","types":"v24@0:8f16f20","window":[[-128,"setSprite:"],[-112,"setString:"],[-96,"setVisible:"],[-80,"setupDynamicFillColorWithNumberOfZones:"],[-64,"stringWithFormat:"],[-48,"unschedule:"],[-32,"actionWithDuration:opacity:"],[-16,"schedule:interval:"],[0,"setupWithTimeRemaining:totalTime:"],[112,"("],[128,"zone"]]}
// Sel_continueToNextReward; selector=continueToNextReward. Find from NativeAutoQueue.h:132.
inline constexpr uintptr_t Sel_continueToNextReward = 0x29CE5D8; // module RVA. @ida {"kind":"selector","selector":"continueToNextReward","types":"v16@0:8","window":[[-128,"AnotherHack"],[-16,"boolValue"],[0,"continueToNextReward"],[16,"createView"],[32,"disableInput"],[48,"leaveState"],[64,"object"],[80,"removeAllChildren"],[96,"stopAllActions"],[112,"string"],[128,"tryOpenNextReward"]]}
// Sel_tryOpenNextReward_2957ED0; selector=tryOpenNextReward. Find from NativeAutoQueue.h:133.
inline constexpr uintptr_t Sel_tryOpenNextReward_2957ED0 = 0x29CE658; // module RVA. @ida {"kind":"selector","selector":"tryOpenNextReward","types":"v16@0:8","window":[[-128,"continueToNextReward"],[-112,"createView"],[-96,"disableInput"],[-80,"leaveState"],[-64,"object"],[-48,"removeAllChildren"],[-32,"stopAllActions"],[-16,"string"],[0,"tryOpenNextReward"],[16,"updateUserData"],[32,"userObject"],[48,"addChild:"],[64,"initWithParameters:"],[80,"isEqualToString:"],[96,"numberWithBool:"],[112,"objectForKey:"],[128,"runAnimationsForSequenceNamed:"]]}
// Class_GenericClaimRewardsMenu; class=GenericClaimRewardsMenu. Find from NativeAutoQueue.h:128.
inline constexpr uintptr_t Class_GenericClaimRewardsMenu = 0x2A6C988; // module RVA. @ida {"kind":"objc_class","class":"GenericClaimRewardsMenu","parent":"ClaimRewardsMenu"}
// Class_MenuGachaOpenChest; class=MenuGachaOpenChest. Find from NativeAutoQueue.h:135.
inline constexpr uintptr_t Class_MenuGachaOpenChest = 0x2ACBBD8; // module RVA. @ida {"kind":"objc_class","class":"MenuGachaOpenChest","parent":"MenuStateNode"}
// Sel_backButtonCallback; selector=backButtonCallback. Find from NativeAutoQueue.h:139.
inline constexpr uintptr_t Sel_backButtonCallback = 0x2ACBD78; // module RVA. @ida {"kind":"selector","selector":"backButtonCallback","types":"v16@0:8","window":[[-112,"NSConstantString"],[-16,"UTF8String"],[0,"backButtonCallback"],[16,"chestEmptied"],[32,"chestPressed"],[48,"disableInput"],[64,"enableInput"],[80,"enter"],[96,"hideConvertedProduct"],[112,"hideGachaExtraItemInfo"],[128,"isInstantChestAvailable"]]}
// Sel_chestPressed; selector=chestPressed. Find from NativeAutoQueue.h:140.
inline constexpr uintptr_t Sel_chestPressed = 0x2ACBD98; // module RVA. @ida {"kind":"selector","selector":"chestPressed","types":"v16@0:8","window":[[-48,"UTF8String"],[-32,"backButtonCallback"],[-16,"chestEmptied"],[0,"chestPressed"],[16,"disableInput"],[32,"enableInput"],[48,"enter"],[64,"hideConvertedProduct"],[80,"hideGachaExtraItemInfo"],[96,"isInstantChestAvailable"],[112,"isShowingAllContent"],[128,"leave"]]}
// Class_MenuGachaOpenChestView; class=MenuGachaOpenChestView. Find from NativeAutoQueue.h:142.
inline constexpr uintptr_t Class_MenuGachaOpenChestView = 0x2ACD518; // module RVA. @ida {"kind":"objc_class","class":"MenuGachaOpenChestView","parent":"CCNodeRGBA"}
// Class_MenuMatchResults; class=MenuMatchResults. Find from NativeAutoQueue.h:268.
inline constexpr uintptr_t Class_MenuMatchResults = 0x2AE1708; // module RVA. @ida {"kind":"objc_class","class":"MenuMatchResults","parent":"MenuStateNode"}
// Sel_getBackButtonOverlayNode_2A64C40; selector=getBackButtonOverlayNode. Find from NativeAutoQueue.h:272.
inline constexpr uintptr_t Sel_getBackButtonOverlayNode_2A64C40 = 0x2AE1A90; // module RVA. @ida {"kind":"selector","selector":"getBackButtonOverlayNode","types":"@16@0:8","window":[[-128,"didFinishUpdateCoinsFromPot"],[-112,"didFinishUpdateSeasonPassPointsFromPot"],[-96,"enter"],[-80,"enterFromStack"],[-64,"fadeOutCoins"],[-48,"fadeOutCoinsFrame"],[-32,"fontSize"],[-16,"getAddFriendButton"],[0,"getBackButtonOverlayNode"],[16,"getDefaultChestNode"],[32,"getUserId"],[48,"hide"],[64,"hideAddFriend"],[80,"hideChat"],[96,"init"],[112,"isBackButtonVisible"],[128,"killPopUps"]]}
// Sel_isBackButtonVisible; selector=isBackButtonVisible. Find from NativeAutoQueue.h:80, NativeAutoQueue.h:82, NativeAutoQueue.h:119, NativeAutoQueue.h:274.
inline constexpr uintptr_t Sel_isBackButtonVisible = 0x2AE1B00; // module RVA. @ida {"kind":"selector","selector":"isBackButtonVisible","types":"c16@0:8","window":[[-128,"getAddFriendButton"],[-112,"getBackButtonOverlayNode"],[-96,"getDefaultChestNode"],[-80,"getUserId"],[-64,"hide"],[-48,"hideAddFriend"],[-32,"hideChat"],[-16,"init"],[0,"isBackButtonVisible"],[16,"killPopUps"],[32,"leave"],[48,"matchEndingSendCoins"],[64,"matchEndingSendSeasonPassPoints"],[80,"onEnterTransitionDidFinish"],[96,"parent"],[112,"pauseSchedulerAndActions"],[128,"position"]]}
// Sel_backButtonCallbackImpl; selector=backButtonCallbackImpl. Find from NativeAutoQueue.h:116, NativeAutoQueue.h:149, NativeAutoQueue.h:198, NativeAutoQueue.h:271.
inline constexpr uintptr_t Sel_backButtonCallbackImpl = 0x2AE3CC8; // module RVA. @ida {"kind":"selector","selector":"backButtonCallbackImpl","types":"v16@0:8","window":[[-96,"__ObjC_Protocol_Holder_Ugly_Hack"],[-64,"NSConstantString"],[-16,"UTF8String"],[0,"backButtonCallbackImpl"],[16,"class"],[32,"disableInput"],[48,"enterAnimation"],[64,"enterAnimationMove"],[80,"init"],[96,"leaveAnimation"],[112,"leaveAnimationMove"],[128,"onMoveAnimationStart"]]}
// Sel_backButtonCallback_2A6A130; selector=backButtonCallback. Find from NativeAutoQueue.h:64.
inline constexpr uintptr_t Sel_backButtonCallback_2A6A130 = 0x2AE7140; // module RVA. @ida {"kind":"selector","selector":"backButtonCallback","types":"v16@0:8","window":[[-128,"__ObjC_Protocol_Holder_Ugly_Hack"],[-96,"NSConstantString"],[-16,"alloc"],[0,"backButtonCallback"],[16,"backButtonCallbackImpl"],[32,"dealloc"],[48,"enter"],[64,"enterAnimationMove"],[80,"getShownOffer"],[96,"leaveAnimationMove"],[112,"name"],[128,"release"]]}
// Sel_hasInputBlocker; selector=hasInputBlocker. Find from NativeAutoQueue.h:223, NativeAutoQueue.h:239.
inline constexpr uintptr_t Sel_hasInputBlocker = 0x2AEC540; // module RVA. @ida {"kind":"selector","selector":"hasInputBlocker","types":"B16@0:8","window":[[-128,"enableTouches"],[-112,"enter"],[-96,"enterFromStack"],[-80,"getCCBName"],[-64,"getCCBSetName"],[-48,"getNode"],[-32,"getOverlayConfig"],[-16,"getOverlayConfig"],[0,"hasInputBlocker"],[16,"init"],[32,"init"],[48,"instance"],[64,"intValue"],[80,"leave"],[96,"leaveToStack"],[112,"limit"],[128,"node"]]}
// Sel_instance; selector=instance. Find from NativeAutoQueue.h:182.
inline constexpr uintptr_t Sel_instance = 0x2AEC570; // module RVA. @ida {"kind":"selector","selector":"instance","types":"@16@0:8","window":[[-128,"getCCBName"],[-112,"getCCBSetName"],[-96,"getNode"],[-80,"getOverlayConfig"],[-64,"getOverlayConfig"],[-48,"hasInputBlocker"],[-32,"init"],[-16,"init"],[0,"instance"],[16,"intValue"],[32,"leave"],[48,"leaveToStack"],[64,"limit"],[80,"node"],[96,"null"],[112,"onEnterAnimationEnd"],[128,"onLeaveAnimationEnd"]]}
// Sel_exitButtonCallback; selector=exitButtonCallback. Find from NativeAutoQueue.h:71.
inline constexpr uintptr_t Sel_exitButtonCallback = 0x2B2BCC8; // module RVA. @ida {"kind":"selector","selector":"exitButtonCallback","types":"v16@0:8","window":[[-128,"autorelease"],[-112,"bookmarksCenter"],[-96,"closeCycleTable"],[-80,"contentSize"],[-64,"count"],[-48,"dealloc"],[-32,"defaultCenter"],[-16,"enterPopup"],[0,"exitButtonCallback"],[16,"firstObject"],[32,"getActiveOffers"],[48,"getActivePromotions"],[64,"getCurrentItem"],[80,"getMaxPopupHeight"],[96,"inShop"],[112,"init"],[128,"init"]]}
// Sel_isTableLocked; selector=isTableLocked. Find from NativeAutoQueue.h:89, NativeAutoQueue.h:90.
inline constexpr uintptr_t Sel_isTableLocked = 0x2B2BD88; // module RVA. @ida {"kind":"selector","selector":"isTableLocked","types":"c16@0:8","window":[[-128,"getCurrentItem"],[-112,"getMaxPopupHeight"],[-96,"inShop"],[-80,"init"],[-64,"init"],[-48,"invertHorizontally"],[-32,"isFullscreen"],[-16,"isScrolling"],[0,"isTableLocked"],[16,"leftButtonPressed"],[32,"lockTable"],[48,"normalNode"],[64,"offerId"],[80,"onEnter"],[96,"onExit"],[112,"onInitError"],[128,"position"]]}
// Class_RewardCollectedPopup; class=RewardCollectedPopup. Find from NativeAutoQueue.h:148.
inline constexpr uintptr_t Class_RewardCollectedPopup = 0x2B53720; // module RVA. @ida {"kind":"objc_class","class":"RewardCollectedPopup","parent":"MenuPopup"}
// Class_TierNode; class=TierNode. Find from NativeAutoQueue.h:316.
inline constexpr uintptr_t Class_TierNode = 0x2BB3DC8; // module RVA. @ida {"kind":"objc_class","class":"TierNode","parent":"MCMenuItemNodeRGBAStatic"}
// Sel_itemPressed; selector=itemPressed. Find from NativeAutoQueue.h:336.
inline constexpr uintptr_t Sel_itemPressed = 0x2BB3FC0; // module RVA. @ida {"kind":"selector","selector":"itemPressed","types":"B16@0:8","window":[[-128,"__ObjC_Protocol_Holder_Ugly_Hack"],[-96,"NSConstantString"],[-48,"defaultCenter"],[-32,"getZEye"],[-16,"isLocked"],[0,"itemPressed"],[16,"loadData"],[32,"node"],[48,"onFocusEnter"],[64,"onFocusLeave"],[80,"parent"],[96,"position"],[112,"scaleX"],[128,"scheduleUpdate"]]}
// Sel_children_2B34AA8; selector=children. Find from NativeAutoQueue.h:305.
inline constexpr uintptr_t Sel_children_2B34AA8 = 0x2BB69B8; // module RVA. @ida {"kind":"selector","selector":"children","types":"@16@0:8","window":[[-128,"NSConstantString"],[-48,"align"],[-32,"alloc"],[-16,"autorelease"],[0,"children"],[16,"class"],[32,"cleanTable"],[48,"contentSize"],[64,"count"],[80,"dealloc"],[96,"defaultCenter"],[112,"disableInput"],[128,"enableInput"]]}
// Sel_count; selector=count. Find from NativeAutoQueue.h:307, NativeTurnClock.h:46.
inline constexpr uintptr_t Sel_count = 0x2BB69F8; // module RVA. @ida {"kind":"selector","selector":"count","types":"Q16@0:8","window":[[-112,"align"],[-96,"alloc"],[-80,"autorelease"],[-64,"children"],[-48,"class"],[-32,"cleanTable"],[-16,"contentSize"],[0,"count"],[16,"dealloc"],[32,"defaultCenter"],[48,"disableInput"],[64,"enableInput"],[80,"firstObject"],[96,"getCurrentSnapTarget"],[112,"getTierId"],[128,"hideRules"]]}
// Sel_isEnabled; selector=isEnabled. Find from NativeAutoQueue.h:75, NativeAutoQueue.h:83, NativeAutoQueue.h:145, NativeAutoQueue.h:321, NativeAutoQueue.h:330.
inline constexpr uintptr_t Sel_isEnabled = 0x2BB6AB8; // module RVA. @ida {"kind":"selector","selector":"isEnabled","types":"c16@0:8","window":[[-128,"enableInput"],[-112,"firstObject"],[-96,"getCurrentSnapTarget"],[-80,"getTierId"],[-64,"hideRules"],[-48,"hideRules"],[-32,"init"],[-16,"init"],[0,"isEnabled"],[16,"isShowingRules"],[32,"lastObject"],[48,"onExitVisibleArea"],[64,"position"],[80,"removeAllChildren"],[96,"rulesOpened"],[112,"safeArea"],[128,"scale"]]}
// Sel_isShowingRules; selector=isShowingRules. Find from NativeAutoQueue.h:330.
inline constexpr uintptr_t Sel_isShowingRules = 0x2BB6AC8; // module RVA. @ida {"kind":"selector","selector":"isShowingRules","types":"c16@0:8","window":[[-128,"firstObject"],[-112,"getCurrentSnapTarget"],[-96,"getTierId"],[-80,"hideRules"],[-64,"hideRules"],[-48,"init"],[-32,"init"],[-16,"isEnabled"],[0,"isShowingRules"],[16,"lastObject"],[32,"onExitVisibleArea"],[48,"position"],[64,"removeAllChildren"],[80,"rulesOpened"],[96,"safeArea"],[112,"scale"],[128,"setContentSizeToParentSize"]]}
// Sel_objectAtIndex; selector=objectAtIndex:. Find from NativeAutoQueue.h:315, NativeTurnClock.h:48, NativeTurnClock.h:51.
inline constexpr uintptr_t Sel_objectAtIndex = 0x2BE26A0; // module RVA. @ida {"kind":"selector","selector":"objectAtIndex:","types":"@24@0:8Q16","window":[[-112,"0"],[-96,"8"],[-64,"@24@0:8r^{?=i^?^?^?^?}16"],[-48,"dealloc"],[-16,"Q16@0:8"],[0,"objectAtIndex:"],[32,"v24@0:8@16"],[48,"insertObject:atIndex:"],[80,"v24@0:8Q16"],[96,"isEqualToArray:"],[128,"Q40@0:8@16{_NSRange=QQ}24"]]}
// ObjcClassUpperBound; reason=No unique symbolic/selector/function anchor. Find from NativeAutoQueue.h:54.
inline constexpr uintptr_t ObjcClassUpperBound = 0x2E74D58; // module RVA. @ida {"kind":"manual","reason":"No unique symbolic/selector/function anchor"}
// SharedDirectorInstance; symbol=_sharedDirector. Find from Main.cpp:437.
inline constexpr uintptr_t SharedDirectorInstance = 0x2F15F78; // module RVA. @ida {"kind":"symbol","symbol":"_sharedDirector","function":false}

// Object layouts: these are NOT module-relative addresses.
// Main.cpp:747 | activeStrikerObj + 16 bytes | localStrikerPos = *(const MCPoint*)(activeStrikerObj + 16);
inline constexpr uintptr_t Field_Main_activeStrikerObj_16 = 0x10; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"activeStrikerObj"}
// Main.cpp:749 | activeStrikerObj + 164 bytes | *(const uint32_t*)(activeStrikerObj + 164) == 1;
inline constexpr uintptr_t Field_Main_activeStrikerObj_164 = 0xA4; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"activeStrikerObj"}
// Main.cpp:756 | activeStrikerObj + 372 bytes | g_ActiveStrikerLevel = *(const uint32_t*)(activeStrikerObj + 372);
inline constexpr uintptr_t Field_Main_activeStrikerObj_372 = 0x174; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"activeStrikerObj"}
// Main.cpp:564 | ctrl + 8 bytes | result = {ctrl, controlId, *(const int*)(ctrl + 8)};
inline constexpr uintptr_t Field_Main_ctrl_8 = 0x8; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"ctrl"}
// Main.cpp:561 | ctrl + 12 bytes | if (*(const uint8_t*)(ctrl + 12) &&
inline constexpr uintptr_t Field_Main_ctrl_12 = 0xC; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"ctrl"}
// Main.cpp:882 | g_LivePhysics + 480 bytes | g_ShotLifecycle.pending || *(const uint8_t*)(g_LivePhysics+480),g_FreezeLines.load());
inline constexpr uintptr_t Field_Main_g_LivePhysics_480 = 0x1E0; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"g_LivePhysics"}
// Main.cpp:794 | localCtrl + 16 bytes | *(const float*)(localCtrl + 16);
inline constexpr uintptr_t Field_Main_localCtrl_16 = 0x10; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"localCtrl"}
// Main.cpp:795 | localCtrl + 240 bytes | isDragging = *(const uint8_t*)(localCtrl + 240) != 0;
inline constexpr uintptr_t Field_Main_localCtrl_240 = 0xF0; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"localCtrl"}
// Main.cpp:559 | node + 32 bytes | const int controlId = *(const int*)(node + 32);
inline constexpr uintptr_t Field_Main_node_32 = 0x20; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"node"}
// Main.cpp:558 | node + 40 bytes | const uintptr_t ctrl = *(const uintptr_t*)(node + 40);
inline constexpr uintptr_t Field_Main_node_40 = 0x28; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"node"}
// Main.cpp:661 | pPhysics + 304 bytes | const double friction = *(const double*)(pPhysics + 304);
inline constexpr uintptr_t Field_Main_pPhysics_304 = 0x130; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"pPhysics"}
// Main.cpp:691 | pPhysics + 480 bytes | const uint8_t isAnimating = *(const uint8_t*)(pPhysics + 480);
inline constexpr uintptr_t Field_Main_pPhysics_480 = 0x1E0; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"pPhysics"}
// Main.cpp:702 | pPuck + 16 bytes | double px = *(double*)(pPuck + 16);
inline constexpr uintptr_t Field_Main_pPuck_16 = 0x10; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"pPuck"}
// Main.cpp:703 | pPuck + 24 bytes | double py = *(double*)(pPuck + 24);
inline constexpr uintptr_t Field_Main_pPuck_24 = 0x18; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"pPuck"}
// Main.cpp:706 | pPuck + 164 bytes | uint32_t state = *(uint32_t*)(pPuck + 164);
inline constexpr uintptr_t Field_Main_pPuck_164 = 0xA4; // manual layout review. @ida {"kind":"layout","source":"Main.cpp","base":"pPuck"}
// NativeAutoQueue.h:331 | candidate + 1336 bytes | const int id=*(const int*)(candidate+1336);
inline constexpr uintptr_t Field_NativeAutoQueue_candidate_1320 = 0x538; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"candidate"}
// NativeAutoQueue.h:327 | candidate + 1344 bytes | const uintptr_t entity=*(const uintptr_t*)(candidate+1344);
inline constexpr uintptr_t Field_NativeAutoQueue_candidate_1328 = 0x540; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"candidate"}
// NativeAutoQueue.h:333 | candidate + 1360 bytes | const uintptr_t layout=*(const uintptr_t*)(candidate+1360);
inline constexpr uintptr_t Field_NativeAutoQueue_candidate_1344 = 0x550; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"candidate"}
// NativeAutoQueue.h:322 | child + 1336 bytes | const int id=*(const int*)(child+1336);
inline constexpr uintptr_t Field_NativeAutoQueue_child_1320 = 0x538; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"child"}
// NativeAutoQueue.h:317 | child + 1344 bytes | const uintptr_t entity=*(const uintptr_t*)(child+1344);
inline constexpr uintptr_t Field_NativeAutoQueue_child_1328 = 0x540; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"child"}
// NativeAutoQueue.h:55 | cls + 16 bytes | const uintptr_t name=*(const uintptr_t*)(cls+16);
inline constexpr uintptr_t Field_NativeAutoQueue_cls_16 = 0x10; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"cls"}
// NativeAutoQueue.h:85 | container + 960 bytes | const uintptr_t carousel=*(const uintptr_t*)(container+960);
inline constexpr uintptr_t Field_NativeAutoQueue_container_936 = 0x3C0; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"container"}
// NativeAutoQueue.h:66 | container + 984 bytes | const uintptr_t popup=*(const uintptr_t*)(container+984);
inline constexpr uintptr_t Field_NativeAutoQueue_container_960 = 0x3D8; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"container"}
// NativeAutoQueue.h:65 | container + 996 bytes | *(const uint8_t*)(container+996)) return false; / / Already leaving.
inline constexpr uintptr_t Field_NativeAutoQueue_container_972 = 0x3E4; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"container"}
// NativeAutoQueue.h:105 | controller + 64 bytes | const uintptr_t view=*(const uintptr_t*)(controller+64);
inline constexpr uintptr_t Field_NativeAutoQueue_controller_64 = 0x40; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"controller"}
// NativeAutoQueue.h:319 | entity + 124 bytes | const unsigned cost=*(const unsigned*)(entity+124);
inline constexpr uintptr_t Field_NativeAutoQueue_entity_124 = 0x7C; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"entity"}
// NativeAutoQueue.h:81 | footer + 960 bytes | const uintptr_t back=*(const uintptr_t*)(footer+960);
inline constexpr uintptr_t Field_NativeAutoQueue_footer_936 = 0x3C0; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"footer"}
// NativeAutoQueue.h:101 | game + 232 bytes | const uintptr_t controller=*(const uintptr_t*)(game+232);
inline constexpr uintptr_t Field_NativeAutoQueue_game_232 = 0xE8; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"game"}
// NativeAutoQueue.h:337 | layout + 968 bytes | *(const uintptr_t*)(layout+968)==entity && unchanged()) {
inline constexpr uintptr_t Field_NativeAutoQueue_layout_944 = 0x3C8; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"layout"}
// NativeAutoQueue.h:99 | manager + 8 bytes | const uintptr_t game=*(const uintptr_t*)(manager+8);
inline constexpr uintptr_t Field_NativeAutoQueue_manager_8 = 0x8; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"manager"}
// NativeAutoQueue.h:170 | manager + 48 bytes | if(!GamePointer(manager) || !*(const uint64_t*)(manager+48)) return;
inline constexpr uintptr_t Field_NativeAutoQueue_manager_48 = 0x30; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"manager"}
// NativeAutoQueue.h:171 | manager + 104 bytes | if(*(const uint8_t*)(manager+104)) {status="Waiting for menu transition";return;}
inline constexpr uintptr_t Field_NativeAutoQueue_manager_104 = 0x68; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"manager"}
// NativeAutoQueue.h:61 | node + 960 bytes | if(*(const uintptr_t*)(node+960)) return false; / / MenuStateNode input blocker.
inline constexpr uintptr_t Field_NativeAutoQueue_node_936 = 0x3C0; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"node"}
// NativeAutoQueue.h:192 | node + 968 bytes | if(*(const int*)(node+968)!=state || !reward.callback ||
inline constexpr uintptr_t Field_NativeAutoQueue_node_944 = 0x3C8; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"node"}
// NativeAutoQueue.h:141 | node + 1016 bytes | const uintptr_t view=*(const uintptr_t*)(node+1016);
inline constexpr uintptr_t Field_NativeAutoQueue_node_992 = 0x3F8; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"node"}
// NativeAutoQueue.h:138 | node + 1056 bytes | !*(const uint8_t*)(node+1056) || *(const uint8_t*)(node+1033) ||
inline constexpr uintptr_t Field_NativeAutoQueue_node_1032 = 0x420; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"node"}
// NativeAutoQueue.h:138 | node + 1057 bytes | !*(const uint8_t*)(node+1032) || *(const uint8_t*)(node+1057) ||
inline constexpr uintptr_t Field_NativeAutoQueue_node_1033 = 0x421; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"node"}
// NativeAutoQueue.h:131 | node + 1064 bytes | return {true,!*(const uint8_t*)(node+1064) &&
inline constexpr uintptr_t Field_NativeAutoQueue_node_1040 = 0x428; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"node"}
// NativeAutoQueue.h:62 | node + 1160 bytes | container=*(const uintptr_t*)(node+1160);
inline constexpr uintptr_t Field_NativeAutoQueue_node_1136 = 0x488; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"node"}
// NativeAutoQueue.h:79 | node + 1168 bytes | const uintptr_t footer=*(const uintptr_t*)(node+1168);
inline constexpr uintptr_t Field_NativeAutoQueue_node_1144 = 0x490; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"node"}
// NativeAutoQueue.h:38 | object + 8 bytes | const size_t size=(tag&1)?*(const size_t*)(object+8):tag>>1;
inline constexpr uintptr_t Field_NativeAutoQueue_object_8 = 0x8; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"object"}
// NativeAutoQueue.h:40 | object + 16 bytes | const uintptr_t data=(tag&1)?*(const uintptr_t*)(object+16):object+1;
inline constexpr uintptr_t Field_NativeAutoQueue_object_16 = 0x10; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"object"}
// NativeAutoQueue.h:73 | popup + 1464 bytes | const uintptr_t close=*(const uintptr_t*)(popup+1464); / / createExitButton 235A75C.
inline constexpr uintptr_t Field_NativeAutoQueue_popup_1448 = 0x5B8; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"popup"}
// NativeAutoQueue.h:72 | popup + 1472 bytes | *(const uint8_t*)(popup+1472)) return false;
inline constexpr uintptr_t Field_NativeAutoQueue_popup_1456 = 0x5C0; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"popup"}
// NativeAutoQueue.h:303 | scroll + 1016 bytes | const uintptr_t table=*(const uintptr_t*)(scroll+1016);
inline constexpr uintptr_t Field_NativeAutoQueue_scroll_992 = 0x3F8; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"scroll"}
// NativeAutoQueue.h:108 | view + 1088 bytes | const uintptr_t back=*(const uintptr_t*)(view+1088); / / Getter 198496C.
inline constexpr uintptr_t Field_NativeAutoQueue_view_1064 = 0x440; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"view"}
// NativeAutoQueue.h:107 | view + 1144 bytes | !GamePointer(*(const uintptr_t*)(view+1144))) return 0;
inline constexpr uintptr_t Field_NativeAutoQueue_view_1120 = 0x478; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"view"}
// NativeAutoQueue.h:143 | view + 1152 bytes | const uintptr_t back=*(const uintptr_t*)(view+1152);
inline constexpr uintptr_t Field_NativeAutoQueue_view_1136 = 0x480; // manual layout review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"view"}
// NativeGoldenShot.h: aim base displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_aim_8 = 0x8; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"aim"}
// NativeGoldenShot.h: controller baseline displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_c_controller_56 = 0x38; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"c.controller"}
// NativeGoldenShot.h: controller closure displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_c_controller_64 = 0x40; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"c.controller"}
// NativeGoldenShot.h: flow state displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_c_flow_784 = 0x310; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"c.flow"}
// NativeGoldenShot.h: flow dispatch displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_c_flow_960 = 0x3C0; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"c.flow"}
// NativeGoldenShot.h: layout bounds displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_c_layout_32 = 0x20; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"c.layout"}
// NativeGoldenShot.h: target node pointer displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_c_targetNode_976 = 0x3E8; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"c.targetNode"}
// NativeGoldenShot.h: target node reference displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_c_targetNode_984 = 0x3F0; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"c.targetNode"}
// NativeGoldenShot.h: controller handle displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_ctrl_8 = 0x8; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"ctrl"}
// NativeGoldenShot.h: controller state displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_ctrl_64 = 0x40; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"ctrl"}
// NativeGoldenShot.h: controller closure displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_ctrl_112 = 0x70; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"ctrl"}
// NativeGoldenShot.h: live physics subobject displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_g_LivePhysics_480 = 0x1E0; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"g_LivePhysics"}
// NativeGoldenShot.h: puck position displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_puck_16 = 0x10; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"puck"}
// NativeGoldenShot.h: puck state displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_puck_164 = 0xA4; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"puck"}
// NativeGoldenShot.h: release handler displacement.
inline constexpr uintptr_t Field_NativeGoldenShot_release_8 = 0x8; // manual layout review. @ida {"kind":"layout","source":"NativeGoldenShot.h","base":"release"}
// NativeMatchContext.h:59 | closure + 8 bytes | out.controller = *(const uintptr_t*)(closure + 8);
inline constexpr uintptr_t Field_NativeMatchContext_closure_8 = 0x8; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"closure"}
// NativeMatchContext.h: control base displacement.
inline constexpr uintptr_t Field_NativeMatchContext_control_32 = 0x20; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"control"}
// NativeMatchContext.h: control delegate displacement.
inline constexpr uintptr_t Field_NativeMatchContext_control_80 = 0x50; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"control"}
// NativeMatchContext.h:141 | coverPlayer + 448 bytes | *(const int*)(coverPlayer+448)==teamId;
inline constexpr uintptr_t Field_NativeMatchContext_coverPlayer_448 = 0x1C0; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"coverPlayer"}
// NativeMatchContext.h:153 | ctrl + 64 bytes | const uintptr_t closure = *(const uintptr_t*)(ctrl + 64);
inline constexpr uintptr_t Field_NativeMatchContext_ctrl_64 = 0x40; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"ctrl"}
// NativeMatchContext.h:129 | disc + 56 bytes | if(*(const int*)(disc+56)==1) out.rules.onboard|=puck_rules::Mask{1}<<id;
inline constexpr uintptr_t Field_NativeMatchContext_disc_56 = 0x38; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"disc"}
// NativeMatchContext.h:99 | localController + 8 bytes | if (out.strikerId != *(const int*)(localController + 8)) return out;
inline constexpr uintptr_t Field_NativeMatchContext_localController_8 = 0x8; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"localController"}
// NativeMatchContext.h:54 | localController + 112 bytes | const uintptr_t closure = *(const uintptr_t*)(localController + 112); / / release delegate+32
inline constexpr uintptr_t Field_NativeMatchContext_localController_112 = 0x70; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"localController"}
// NativeMatchContext.h:163 | match.controller + 56 bytes | const uintptr_t input = *(const uintptr_t*)(match.controller + 56);
inline constexpr uintptr_t Field_NativeMatchContext_match_controller_56 = 0x38; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"match.controller"}
// NativeMatchContext.h:84 | out.controller + 72 bytes | out.model = *(const uintptr_t*)(out.controller + 72);
inline constexpr uintptr_t Field_NativeMatchContext_out_controller_72 = 0x48; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.controller"}
// NativeMatchContext.h:102 | out.model + 640 bytes | const uintptr_t teams = *(const uintptr_t*)(out.model + 640);
inline constexpr uintptr_t Field_NativeMatchContext_out_model_640 = 0x280; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.model"}
// NativeMatchContext.h:103 | out.model + 648 bytes | const uintptr_t teamsEnd = *(const uintptr_t*)(out.model + 648);
inline constexpr uintptr_t Field_NativeMatchContext_out_model_648 = 0x288; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.model"}
// NativeMatchContext.h:90 | out.model + 664 bytes | out.player = *(const uintptr_t*)(out.model + 664);
inline constexpr uintptr_t Field_NativeMatchContext_out_model_664 = 0x298; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.model"}
// NativeMatchContext.h:87 | out.model + 744 bytes | const unsigned allocated=*(const unsigned*)(out.model+744);
inline constexpr uintptr_t Field_NativeMatchContext_out_model_744 = 0x2E8; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.model"}
// NativeMatchContext.h:89 | out.model + 752 bytes | out.turn = *(const uintptr_t*)(out.model + 752);
inline constexpr uintptr_t Field_NativeMatchContext_out_model_752 = 0x2F0; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.model"}
// NativeMatchContext.h:101 | out.player + 448 bytes | const int teamId = *(const int*)(out.player + 448);
inline constexpr uintptr_t Field_NativeMatchContext_out_player_448 = 0x1C0; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.player"}
// NativeMatchContext.h:121 | out.turn + 32 bytes | const uintptr_t begin=*(const uintptr_t*)(out.turn+32),end=*(const uintptr_t*)(out.turn+40);
inline constexpr uintptr_t Field_NativeMatchContext_out_turn_32 = 0x20; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.turn"}
// NativeMatchContext.h:121 | out.turn + 40 bytes | const uintptr_t begin=*(const uintptr_t*)(out.turn+32),end=*(const uintptr_t*)(out.turn+40);
inline constexpr uintptr_t Field_NativeMatchContext_out_turn_40 = 0x28; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.turn"}
// NativeMatchContext.h:93 | out.turn + 80 bytes | const uintptr_t baselineOwner = *(const uintptr_t*)(out.turn + 80);
inline constexpr uintptr_t Field_NativeMatchContext_out_turn_80 = 0x50; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.turn"}
// NativeMatchContext.h:92 | out.turn + 88 bytes | const uintptr_t active = *(const uintptr_t*)(out.turn + 88);
inline constexpr uintptr_t Field_NativeMatchContext_out_turn_88 = 0x58; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.turn"}
// NativeMatchContext.h:136 | out.turn + 240 bytes | out.rules.queenState=*(const int*)(out.turn+240);
inline constexpr uintptr_t Field_NativeMatchContext_out_turn_240 = 0xF0; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.turn"}
// NativeMatchContext.h:137 | out.turn + 248 bytes | const uintptr_t coverPlayer=*(const uintptr_t*)(out.turn+248);
inline constexpr uintptr_t Field_NativeMatchContext_out_turn_248 = 0xF8; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"out.turn"}
// NativeMatchContext.h:28 | s + 8 bytes | const size_t length=(tag&1)?*(const size_t*)(s+8):tag>>1;
inline constexpr uintptr_t Field_NativeMatchContext_s_8 = 0x8; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"s"}
// NativeMatchContext.h:30 | s + 16 bytes | const uintptr_t data=(tag&1)?*(const uintptr_t*)(s+16):s+1;
inline constexpr uintptr_t Field_NativeMatchContext_s_16 = 0x10; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"s"}
// NativeMatchContext.h:69 | typeInfo + 8 bytes | const uintptr_t typeName = *(const uintptr_t*)(typeInfo + 8);
inline constexpr uintptr_t Field_NativeMatchContext_typeInfo_8 = 0x8; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"typeInfo"}
// NativeMatchContext.h:80 | typeInfo + 16 bytes | typeInfo = *(const uintptr_t*)(typeInfo + 16);
inline constexpr uintptr_t Field_NativeMatchContext_typeInfo_16 = 0x10; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"typeInfo"}
// NativeMatchContext.h:167 | vt + 72 bytes | const uintptr_t fn = *(const uintptr_t*)(vt + 72);
inline constexpr uintptr_t Field_NativeMatchContext_vt_72 = 0x48; // manual layout review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"vt"}
// NativeTurnClock.h:22 | avatar + 968 bytes | avatar=*(const uintptr_t*)(avatar+968);start=imp(avatar,0x28B1D30);
inline constexpr uintptr_t Field_NativeTurnClock_avatar_944 = 0x3C8; // manual layout review. @ida {"kind":"layout","source":"NativeTurnClock.h","base":"avatar"}
// NativeTurnClock.h:25 | avatar + 1088 bytes | const uintptr_t timer=*(const uintptr_t*)(avatar+1088);
inline constexpr uintptr_t Field_NativeTurnClock_avatar_1064 = 0x440; // manual layout review. @ida {"kind":"layout","source":"NativeTurnClock.h","base":"avatar"}
// NativeTurnClock.h:37 | controller + 120 bytes | uintptr_t link=*(const uintptr_t*)(controller+120);
inline constexpr uintptr_t Field_NativeTurnClock_controller_120 = 0x78; // manual layout review. @ida {"kind":"layout","source":"NativeTurnClock.h","base":"controller"}
// NativeTurnClock.h:39 | link + 24 bytes | const uintptr_t node=*(const uintptr_t*)(link+24);
inline constexpr uintptr_t Field_NativeTurnClock_link_24 = 0x18; // manual layout review. @ida {"kind":"layout","source":"NativeTurnClock.h","base":"link"}
// NativeTurnClock.h:19 | node + 960 bytes | uintptr_t avatar=*(const uintptr_t*)(node+960);
inline constexpr uintptr_t Field_NativeTurnClock_node_936 = 0x3C0; // manual layout review. @ida {"kind":"layout","source":"NativeTurnClock.h","base":"node"}
// NativeTurnClock.h:17 | node + 1008 bytes | !SameNativePlayer(*(const uintptr_t*)(node+1008),player) ||
inline constexpr uintptr_t Field_NativeTurnClock_node_984 = 0x3F0; // manual layout review. @ida {"kind":"layout","source":"NativeTurnClock.h","base":"node"}
// NativeTurnClock.h:18 | node + 1016 bytes | !*(const uint8_t*)(node+1016)) return -1;
inline constexpr uintptr_t Field_NativeTurnClock_node_992 = 0x3F8; // manual layout review. @ida {"kind":"layout","source":"NativeTurnClock.h","base":"node"}
// NativeTurnClock.h:29 | timer + 984 bytes | const double total=*(const float*)(timer+984),left=*(const float*)(timer+964);
inline constexpr uintptr_t Field_NativeTurnClock_timer_960 = 0x3D8; // manual layout review. @ida {"kind":"layout","source":"NativeTurnClock.h","base":"timer"}
// NativeTurnClock.h:29 | timer + 988 bytes | const double total=*(const float*)(timer+960),left=*(const float*)(timer+988);
inline constexpr uintptr_t Field_NativeTurnClock_timer_964 = 0x3DC; // manual layout review. @ida {"kind":"layout","source":"NativeTurnClock.h","base":"timer"}
// DiscPhysics position vector; getPuckPhysics/getStrikerPhysics result. Source: NativeShotSimulation.h.
inline constexpr uintptr_t DiscPhysicsPosition = 0x10; // layout/size review. @ida {"kind":"layout","source":"NativeShotSimulation.h","base":"DiscPhysicsPosition"}
// DiscPhysics lifecycle enum: 1 onboard, 2/3 pocketed. Source: NativeShotSimulation.h.
inline constexpr uintptr_t DiscPhysicsLifecycle = 0xA4; // layout/size review. @ida {"kind":"layout","source":"NativeShotSimulation.h","base":"DiscPhysicsLifecycle"}
// TableLogic moving flag checked before isolated shot simulation. Source: NativeShotSimulation.h.
inline constexpr uintptr_t TableLogicMoving = 0x1E0; // layout/size review. @ida {"kind":"layout","source":"NativeShotSimulation.h","base":"TableLogicMoving"}
// DiscPhysics constructor 0x190DB1C radius double; not +152 drag config. Source: NativeDiscGeometry.h.
inline constexpr uintptr_t DiscPhysicsRadius = 0x20; // layout/size review. @ida {"kind":"layout","source":"NativeDiscGeometry.h","base":"DiscPhysicsRadius"}
// Full TableLogic allocation size; inspect constructor/copy/destructor together. Source: NativeTableCopy.h.
inline constexpr uintptr_t TableLogicObjectSize = 0x240; // layout/size review. @ida {"kind":"layout","source":"NativeTableCopy.h","base":"TableLogicObjectSize"}
// TableLogic callback subobject copied by assignCallbacks. Source: NativeTableCopy.h.
inline constexpr uintptr_t TableLogicCallbacks = 0x10; // layout/size review. @ida {"kind":"layout","source":"NativeTableCopy.h","base":"TableLogicCallbacks"}
// Contact record stride from TableLogic collision append 0x1A944F4. Source: NativeCollisionHistory.h.
inline constexpr uintptr_t ContactRecordSize = 0x48; // layout/size review. @ida {"kind":"layout","source":"NativeCollisionHistory.h","base":"ContactRecordSize"}
// TableLogic vector of disc-disc contacts. Source: NativeCollisionHistory.h.
inline constexpr uintptr_t TableLogicDiscContacts = 0x1F8; // layout/size review. @ida {"kind":"layout","source":"NativeCollisionHistory.h","base":"TableLogicDiscContacts"}
// TableLogic vector of edge/vertex contacts. Source: NativeCollisionHistory.h.
inline constexpr uintptr_t TableLogicWallContacts = 0x210; // layout/size review. @ida {"kind":"layout","source":"NativeCollisionHistory.h","base":"TableLogicWallContacts"}
// Collision record first disc pointer. Source: NativeCollisionHistory.h.
inline constexpr uintptr_t ContactFirstDisc = 0x18; // layout/size review. @ida {"kind":"layout","source":"NativeCollisionHistory.h","base":"ContactFirstDisc"}
// Collision record second disc pointer. Source: NativeCollisionHistory.h.
inline constexpr uintptr_t ContactSecondDisc = 0x20; // layout/size review. @ida {"kind":"layout","source":"NativeCollisionHistory.h","base":"ContactSecondDisc"}
// arm64 native vector end pointer relative to begin slot. Source: NativeCollisionHistory.h.
inline constexpr uintptr_t VectorEndPointer = 0x8; // layout/size review. @ida {"kind":"layout","source":"NativeCollisionHistory.h","base":"VectorEndPointer"}
// TableNode local controller map; VisitRuntimeMap. Source: Main.cpp.
inline constexpr uintptr_t TableControlMap = 0x528; // layout/size review. @ida {"kind":"layout","source":"Main.cpp","base":"TableControlMap"}
// TableNode physics engine pointer verified in update hook. Source: Main.cpp.
inline constexpr uintptr_t TablePhysicsEngine = 0x3D0; // layout/size review. @ida {"kind":"layout","source":"Main.cpp","base":"TablePhysicsEngine"}
// Team asset string used to identify queen/own puck type. Source: NativeMatchContext.h.
inline constexpr uintptr_t TeamAssetString = 0x20; // layout/size review. @ida {"kind":"layout","source":"NativeMatchContext.h","base":"TeamAssetString"}
// Tier scroll mode string: discpool/pointcarrom/carrom. Source: NativeAutoQueue.h.
inline constexpr uintptr_t TierScrollModeString = 0x3C8; // layout/size review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"TierScrollModeString"}
// Tier entity currency string; require coins. Source: NativeAutoQueue.h.
inline constexpr uintptr_t TierCurrencyString = 0x80; // layout/size review. @ida {"kind":"layout","source":"NativeAutoQueue.h","base":"TierCurrencyString"}
} // namespace offsets
