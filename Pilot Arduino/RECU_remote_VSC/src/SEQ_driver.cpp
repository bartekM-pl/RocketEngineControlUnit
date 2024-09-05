#include "Arduino.h"

#include "SEQ_driver.h"

static bool seq_armed  = false;
static bool seq_launch = false;
static bool seq_change = false;

void SEQ_init(){
    seq_armed = false;
}

void SEQ_reset(){
    seq_armed = false;
    seq_launch = false;
}

void SEQ_srv(bool sw_arm, bool sw_ign){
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

bool SEQ_getArmingState(){
    return seq_armed;
}

String SEQ_getStateString(){
    return seq_armed?"ARMED":"SAFE";
}

bool SEQ_getLaunchState(){
    return seq_launch;
}

bool SEQ_getChange(){
    bool tmp = seq_change;
    seq_change = false;

    return tmp;
}