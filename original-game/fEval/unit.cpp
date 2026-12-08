//unit.cpp

#ifndef _UNIT_
#define _UNIT_

#include "unit.h"

template <class Type>
Type C1OpUnit<Type>::operator()()
{
	return reffunc((*a1)());
}

template <class Type>
Type C2OpUnit<Type>::operator()()
{
	return reffunc((*a1)(),(*a2)());
}

#endif //_UNIT_