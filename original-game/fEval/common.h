//common.h
/*
	Funkcje pomocnicze
*/

#ifndef _COMMON_H_
#define _COMMON_H_

#include <iostream>

//#define ERR(D) std::cerr << "Error at " << __LINE__ << " in file "<< __FILE__ <<" in function " << __FUNCTION__ << ": " << (D) <<std::endl;

//!Definiuje zachowanie przy bledzie
#define ERR(A) std::cerr << A << std::endl;

//przeciazane funkcje math.h dla typu int
int sin(int);
int cos(int);
int tan(int);
int floor(int);
int ceil(int);
int pow(int,int);

#endif //_COMMON_H_