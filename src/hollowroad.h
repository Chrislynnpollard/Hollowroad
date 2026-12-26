#pragma once

#ifdef CARDPUTER_HOLLOWROAD
void hollowRoadSetup();
void hollowRoadLoop();
bool hollowRoadReady();
bool hollowRoadAttachFrame();
void hollowRoadDetachFrame();
void hollowRoadSetActive(bool active);
void hollowRoadSetKeys(bool up, bool down, bool left, bool right,
                       bool enter, bool back, bool space);
bool hollowRoadServiceFlushRequested();
void hollowRoadToggleLog();
void hollowRoadKey(char key);
#endif