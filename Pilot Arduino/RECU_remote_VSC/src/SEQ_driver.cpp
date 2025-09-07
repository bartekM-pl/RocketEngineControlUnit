#include "Arduino.h"
#include "BOARD.h"
#include "SEQ_driver.h"

static bool seq_armed  = false;
static bool seq_launch = false;
static bool seq_abort  = false;
static bool seq_change = false;

const char * string_disarmed = "SAFE";
const char * string_armed    = "ARMED";
const char * string_abort    = "ABORT";


void SEQ_init(){
    seq_armed = false;
}

void SEQ_reset(){
    seq_armed = false;
    seq_launch = false;
}

void SEQ_srv(bool sw_arm, bool sw_ign, bool sw_abort){
    #ifdef CFG_ABORT_SUPPORT
    // Abort if both buttons pressed
    if(sw_abort){
        seq_change = true;
        seq_abort  = true;
        return;
    }

    if(seq_abort)
        return;

    #endif
    // ARM pressed
    if(sw_arm){
        seq_change = true;
        //Seq disarmed -> ARM sequence
        if(seq_armed == false){
            seq_armed = true;
        }
        //Seq armed -> DISARM sequence
        else{
            seq_armed = false;
            seq_launch = false;
        }
    } 

    if(sw_ign){
        seq_change = true;
        if(seq_armed == true){
            seq_launch = true;
        }
        else {
            seq_launch = false;
        }
    }
}

String SEQ_getStateString(){
    if(seq_abort)
        return string_abort;

    if(seq_armed)
        return string_armed;

    else
        return string_disarmed;
}

bool SEQ_getArmingState(){
    return seq_armed;
}

bool SEQ_getLaunchState(){
    return seq_launch;
}

bool SEQ_getAbortState(){
    return seq_abort;
}

bool SEQ_getChange(){
    bool tmp = seq_change;
    seq_change = false;

    return tmp;
}