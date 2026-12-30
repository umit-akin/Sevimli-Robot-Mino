package com.mino.companion;
/** Tickets invalidate the timeout from every completed or cancelled GATT operation. */
final class OpWatchdog {
    private int ticket;
    private boolean active;
    int start(){active=true;return ++ticket;}
    boolean current(int id){return active&&id==ticket;}
    void finish(){active=false;ticket++;}
}
