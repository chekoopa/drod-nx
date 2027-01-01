#pragma once
#include <string>

struct BackupSettings {
    enum Frequency { Daily, ThreeDays, Weekly, EveryStart, Off, Count };
    Frequency frequency=Daily;
    unsigned keep=1;

    static const char* key(Frequency f) {
        static const char* values[]={"daily","3days","weekly","startup","off"};
        return values[f];
    }
    static BackupSettings parse(const std::string& value,const std::string& copies) {
        BackupSettings s;
        for (int i=0;i<Count;++i)
            if (value==key(Frequency(i))) s.frequency=Frequency(i);
        if (copies=="2") s.keep=2;
        return s;
    }
    // Count calendar days independently of clock time and DST.
    static int ordinal(unsigned date) {
        int y=date/10000, m=date/100%100, d=date%100;
        if (m<3) { --y; m+=12; }
        return 365*y+y/4-y/100+y/400+(153*(m-3)+2)/5+d;
    }
    bool due(unsigned last,unsigned today) const {
        if (frequency==Off) return false;
        if (!last || frequency==EveryStart || today<last) return true;
        const int interval=frequency==Weekly ? 7 : frequency==ThreeDays ? 3 : 1;
        return ordinal(today)-ordinal(last)>=interval;
    }
};
