#ifndef _QF_H_
#define _QF_H_

template<class T>
class QF
{
public:
	typedef T (*RefFunc)(T);

	T Rect(T,T,int,RefFunc);
	T Trapez(T,T,int,RefFunc);
	T Simpson(T,T,int,RefFunc);
	T Newton(T,T,int,RefFunc);
};

#endif