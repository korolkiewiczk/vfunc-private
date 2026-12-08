#include "qf.h"

template <class T>
T QF<T>::Rect(T a,T b,int n,RefFunc f)
{
	T h=(b-a)/(T)n;
	T s=0;
	T a0=a+h/2;

	for (int i=0; i<n; i++)
	{
		s+=f(a0+(T)i*h);
	}
	return s*h;
}

template <class T>
T QF<T>::Trapez(T a,T b,int n,RefFunc f)
{
	T h=(b-a)/(T)n;
	T s=(f(a)+f(b))/2;

	for (int i=1; i<n; i++)
	{
		s+=f(a+(T)i*h);
	}
	return s*h;
}

template <class T>
T QF<T>::Simpson(T a,T b,int n,RefFunc f)
{
	T h=(b-a)/(T)n;
	T s=(f(a)+f(b))/2;

	for (int i=1; i<n; i++)
	{
		s+=f(a+(T)i*h)+2*f(a+(T)i*h-h/2);
	}
	s+=2*f(a+(T)n*h-h/2);
	return s*h/3;
}

template <class T>
T QF<T>::Newton(T a,T b,int n,RefFunc f)
{
	T h=(b-a)/(T)n;
	T s=f(a)+f(b)+3*(f(a+h/3)+f(a+2*h/3));

	for (int i=1; i<n; i++)
	{
		s+=2*f(a+(T)i*h)+3*(f(a+(T)i*h+h/3)+f(a+(T)i*h+2*h/3));
	}
	return s*h/8;
}