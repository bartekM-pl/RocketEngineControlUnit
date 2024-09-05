#pragma once


void SEQ_init();
void SEQ_reset();
void SEQ_srv(bool sw_arm, bool sw_ign);
bool SEQ_getArmingState();
String SEQ_getStateString();
bool SEQ_getLaunchState();
bool SEQ_getChange();