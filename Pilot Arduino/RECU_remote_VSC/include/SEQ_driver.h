#pragma once


void SEQ_init();
void SEQ_reset();
void SEQ_srv(bool sw_arm, bool sw_ign, bool sw_abort);
String SEQ_getStateString();
bool SEQ_getArmingState();
bool SEQ_getLaunchState();
bool SEQ_getAbortState();
bool SEQ_getChange();