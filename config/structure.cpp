#include "structure.h"
#include <QtMath>

quint8 fromOctal(int octal) {
    int decimalNum = 0 , i = 0 , rem;
    while( octal != 0 ) {
        rem = octal % 10;
        octal /= 10;
        decimalNum += rem * qPow(8,i);
        i++;
    }
    return decimalNum;
}
