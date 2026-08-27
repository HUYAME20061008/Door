#include "head.h"
using namespace std;

Dor::Dor(bool binding) : x(0), y(0), have(false), have_old(false), visit(false), out(false), binding(binding)
{
    dors.push_back(this); // 将自身加入全局列表
}
Dor::Dor(float x, float y) : x(x), y(y), have(false), have_old(false), visit(false), out(false), binding(false)
{
    dors.push_back(this); // 将自身加入全局列表
}
Dor::~Dor()
{
    // 1. 遍历所有 和我相连的Dor，把【我】从对方的line移除
    for (Dor *neighbor : line)
    {
        // neighbor的line删掉this
        neighbor->line.erase(
            std::remove(neighbor->line.begin(), neighbor->line.end(), this),
            neighbor->line.end());
    }
    if (have)
        for (Dor *neighbor : line)
        {
            if (!neighbor->for_dor())
                neighbor->for_dor(2);
        }
    // 2. 清空自己的连接列表
    line.clear();
    dors.erase(std::remove(dors.begin(), dors.end(), this), dors.end()); // 从全局列表中移除
}
Dor &Dor::operator+=(Dor &other)
{
    if (this == &other)
        return *this; // 防止自连接
    for (const auto &d : line)
    {
        if (d == &other)
            return *this; // 已经存在连接
    }
    if (this->visit != other.visit)
        for_dor();
    line.push_back(&other);
    other.line.push_back(this);
    return *this;
}
Dor &Dor::operator-=(Dor &other)
{
    line.erase(std::remove(line.begin(), line.end(), &other), line.end());
    other.line.erase(std::remove(other.line.begin(), other.line.end(), this), other.line.end());
    return *this;
}
bool Dor::for_dor(int function = 0)
{
    bool ret = false;
    bool signal = !this->visit;
    queue<Dor *> q;
    if (function == 1)
        this->have = true;
    else if (function == 2)
        this->have = false;
    if (this->out)
        ret = true;
    this->visit = signal;
    q.push(this);
    while (!q.empty())
    {
        Dor *current = q.front();
        if (function == 1)
            current->have = true;
        else if (function == 2)
            current->have = false;
        if (current->out)
            ret = true;
        q.pop();
        for (Dor *neighbor : current->line)
        {
            if (neighbor->visit != signal)
            {
                // if (neighbor->out)
                //      ret = true;
                neighbor->visit = signal;
                q.push(neighbor);
            }
        }
    }
    return ret;
}
void Dor::DeleteLine()
{
    for (Dor *neighbor : line)
    {
        neighbor->line.erase(std::remove(neighbor->line.begin(), neighbor->line.end(), this), neighbor->line.end());
    }
    line.clear();
}
vector<Dor *> Dor::getLine()
{
    return line;
}

Door::Door(int t, float x, float y, float w, float h) : type(t), x(x), y(y), w(w), h(h)
{
    
    doors.push_back(this); // 将自身加入全局列表
    if (type != 9)
    {
        output = new Dor(true);
        if(type==10)
        output->x = x + w/2;
        else
        output->x = x + w;
        output->y = y + h / 2;
    }
    switch (type)
    {
    case 0:
    case 3:
    case 9:
        input.push_back(new Dor(true));
        // dors.push_back(d1);
        input[0]->x = x;
        input[0]->y = y + h / 2;
        break;
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
    case 7:
        Dor *d1 = new Dor(true);
        Dor *d2 = new Dor(true);
        input.push_back(d1);
        input.push_back(d2);
        // dors.push_back(d1);
        // dors.push_back(d2);
        input[0]->x = x;
        input[0]->y = y + h / 4;
        input[1]->x = x;
        input[1]->y = y + 3 * h / 4;
        break;
    }
}
Door::~Door()
{
    doors.erase(std::remove(doors.begin(), doors.end(), this), doors.end());
    // 删除输入引脚
    for (Dor *d : input)
    {
        delete d;
    }
    input.clear();
    // 删除输出引脚
    // dors.erase(std::remove(dors.begin(), dors.end(), output), dors.end());
    if (type != 9)
        delete output;
}
void Door::move(float dx, float dy)
{
    x += dx;
    y += dy;
    for (Dor *d : input)
    {
        d->x += dx;
        d->y += dy;
    }
    if (type != 9)
    {
        output->x += dx;
        output->y += dy;
    }
}
// 逻辑运算，每一帧调用
void Door::calc()
{
    if (!output)
        return;
    bool res;

    switch (type)
    {
    case 0:
        // 非门：1个输入
        res = input[0]->have_old;
        break;
    case 3:
        // 非门：1个输入
        res = !input[0]->have_old;
        break;
    case 1:
        res = input[0]->have_old && input[1]->have_old;
        break;
    case 2:
        res = input[0]->have_old || input[1]->have_old;
        break;
    case 4:
        res = !(input[0]->have_old && input[1]->have_old);
        break;
    case 5:
        res = !(input[0]->have_old || input[1]->have_old);
        break;
    case 6:
        res = input[0]->have_old ^ input[1]->have_old;
        break;
    case 7:
        res = !(input[0]->have_old ^ input[1]->have_old);
        break;
    case 8:
        res = output->out;
    default:
        res = false;
    }
    // 设置输出引脚电平
    if (type != 9 && type != 8)
        output->out = res;
    if (type != 9)
    {
        if (res || (type == 8 && output->out))
        {
            output->have = true;
            output->for_dor(1);
        }
        else
        {
            if (!output->for_dor())
                output->for_dor(2);
        }
    }
}
