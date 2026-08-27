#ifndef DOOR_H
#define DOOR_H
#include "head.h"
using namespace std;
enum
{
    CHARGING = 1,
    DISABILITY = 2,
};
class Dor
{
    friend class Dor;

public:
    float x, y,r;
    bool have, have_old,out,binding;
    vector<Dor *> line;

private:
    bool visit;

public:
    Dor(bool binding = false);
    Dor(float x,float y);
    ~Dor();
    Dor &operator+=(Dor &other);
    Dor &operator-=(Dor &other);
    bool for_dor(int function = 0);
    void DeleteLine();
    vector<Dor *> getLine();
};

class Door
{
public:
    int type;
    vector<Dor *> input;
    Dor *output;
    float x, y, w, h;
    Door(int t, float x, float y, float w, float h);
    ~Door();
    void move(float dx, float dy);
    // 逻辑运算，每一帧调用
    void calc();
};

class Dooor{
    public:
    vector<Door*>doors;
    vector<Dor*>dors;
    vector<Dooor*>dooors;
    string name;
};

#endif // DOOR_H