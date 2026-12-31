#include "Trial.h"

int main(int argc, char** argv)
{
    const int Only=argc==2 ? std::stoi(argv[1]) : -1;
    if (Only<-1 || Only>=Stages || argc>2) return 1;
    std::array<Trial,Stages> Trials;
    for (int i=0;i<Stages;++i)
        if ((Only<0 || Only==i) && !Trials[i].Seed(i)) return 2;
    // Rotate the starting stage every day so host scheduling noise is shared.
    for (int Day=1;Day<=Days;++Day)
        for (int j=0;j<Stages;++j)
        {
            int i=(Day+j)%Stages;
            if ((Only<0 || Only==i) && !Trials[i].RunDay(Day)) return 3;
        }
    std::cout << "stage,work,cpu_s,wall_s,p95_us,p99_us,max_us,foraged,sheltered,meals,jobs,gifts,lessons,trades,raids,opened,closed\n";
    for (int i=0;i<Stages;++i)
        if ((Only<0 || Only==i) && !Trials[i].Print(i)) return 4;
}
