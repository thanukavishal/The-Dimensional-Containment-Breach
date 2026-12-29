#pragma once
#include <array>

// Two-ended channels. A valid route must connect the west inlet to the east drain,
// with reciprocal connections at every tile; decorative tiles need not be connected.
class EscapePuzzle {
public:
    enum Direction { North=0, East=1, South=2, West=3 };
    int selected() const { return selection; }
    bool solved() const { return complete; }
    bool attempted() const { return failed; }
    void select(int index) { if(index>=0 && index<9) selection=index; }
    void move(int dx,int dy) {
        selection=((selection/3+dy+3)%3)*3+(selection%3+dx+3)%3;
    }
    void rotate(int direction=1) {
        if(complete) return;
        turns[selection]=(turns[selection]+direction+4)%4; failed=false;
    }
    int mask(int index) const {
        int shape=(index==2 || index==4 || index==6)?5:3;
        int rotation=turns[index];
        return ((shape<<rotation)|(shape>>(4-rotation)))&15;
    }
    bool connected(int index) const { std::array<bool,9> reached{}; trace(reached); return reached[index]; }
    bool aligned() const { std::array<bool,9> reached{}; return trace(reached); }
    bool submit(bool mechanismActive) {
        if(complete) return true;
        if(!mechanismActive) return false;
        complete=aligned(); failed=!complete; return complete;
    }
    void reset() { *this=EscapePuzzle(); }
    static bool nearby(float x,float y,float z) {
        float dx=x-9.4f,dz=z-9.4f;
        return dx*dx+dz*dz<3.2f*3.2f && y>=0.6f && y<=3.5f;
    }
private:
    bool trace(std::array<bool,9>& reached) const {
        int tile=3,entry=West;
        for(int step=0;step<9;++step) {
            int ports=mask(tile);
            if(reached[tile] || !(ports&(1<<entry))) return false;
            reached[tile]=true;
            int exit=0;
            while(exit==entry || !(ports&(1<<exit))) ++exit;
            int row=tile/3,col=tile%3;
            if(exit==North) --row; if(exit==East) ++col;
            if(exit==South) ++row; if(exit==West) --col;
            if(row<0 || row>=3 || col<0 || col>=3) return tile==5 && exit==East;
            tile=row*3+col; entry=(exit+2)%4;
        }
        return false;
    }
    std::array<int,9> turns={0,0,1,0,1,0,1,2,2};
    int selection=0;
    bool complete=false,failed=false;
};
