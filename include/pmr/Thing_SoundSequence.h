#ifndef PMR_THING_SOUNDSEQUENCE_H
#define PMR_THING_SOUNDSEQUENCE_H

class ThingManager_Process;
class Thing_Base;
class Player_Base;
class Vector;
struct Script_Sound_Sequence;

Thing_Base* Thing_SoundSequence_Play(ThingManager_Process* tm, Script_Sound_Sequence* script, Vector* pos, char flag,
                                     Player_Base* player);
Thing_Base* Thing_SoundSequence_PlayQueued(ThingManager_Process* tm, Script_Sound_Sequence* script, Vector* pos);
void Thing_SoundSequence_Stop(ThingManager_Process* tm, Thing_Base* thing);
void Thing_SoundSequence_ClearQueue(ThingManager_Process* tm);
int Thing_SoundSequence_GetTotalElementsInQueue(ThingManager_Process* tm);

#endif
