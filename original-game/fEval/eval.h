//eval.h

#ifndef _EVAL_H_
#define _EVAL_H_

#include <vector>
#include <stack>

using namespace std;

#include "unit.h"
#include "flib.h"

//!Struktura przechowuje opis operatora binarnego
typedef struct _TOperator
{
	char *opstr;		//!Ciag znakow operatora
	char *fname;		//!Nazwa funkcji dwuargumentowej odpowiadajaca operatorowi
	int pr;				//!Priorytet operatora
} TOperator;



//!Klasa umozliwiajaca obliczanie wartosci wyrazen
template<class Type>
class CEval
{
private:
//pola prywatne
	CBaseUnit<Type> *root;		//korzen drzewa wyrazen

	
	static CFLib stdlib;		//standardowa biblioteka zmiennych i funkcji
								//niezalezna od objektu
	CFLib		 extlib;		//rozszerzona biblioteka zmiennych i funkcji
								//konkretna dla objektu

	char *expression;			//zapamietane wyrazenie jako ciag znakow

	vector<char*> local_names;					//nazwy zmiennych lokalnych
	vector<Type*> local_ptr;					//adresy do tych zmiennych

	vector<Type*> global_ptr;					//adresy do zmiennych globalnych (tworzone przez AddVar)
												//pamietamy je, aby usunac je na koncu istnienia obiektu

//metody prywatne
	void reset(const char *s="");				//zwalnia pamiec na korzen i ciag identyfikujacy wyrazenie

	void dellocals();							//usuwa zmienne lokalne z extlib

	TNodeElement *findoperator(char *,int&);	//wyszukuje dany operator

	int getchartype(int,int);					//zwraca typ znaku
												//wedlug ponizszego 'enuma'

	enum CharTypes
	{
		CT_Null,
		CT_Number,
		CT_Operator,
		CT_LBracket,	//(
		CT_RBracket,	//)
		CT_Comma,		//,
		CT_Name
	};

	char *getelement(int&,char*,int&,int);		//zwraca pojedynczy element wyrazenia w postaci ciagu znakow
												//albo zero, jesli doszlismy do konca wyrazenia
												//dodatkowo w ostatnim parametrze zwraca typ elementu
												//wymagany jest brak odstepow w wyrazeniu

	int unitfromnodeelement(TNodeElement *,		//tworzy nowy objekt CBaseUnit w zaleznosci
		stack< CBaseUnit<Type>* >&);			//od rodzaju TNodeElement i daje go na stos (2 param.)

	//priorytety wewnetrzne
	enum Priorities
	{
		Priority_Bracket=1000,
		Priority_Comma=900
	};

	void init();								//initializuje klase
	void copy(CEval &);							//kopiuje elementy


public:
	CEval();
	~CEval();

	//!Konstruktor kopiujacy
	/*!
	 * Tworzy nowe drzewo wyrazen na podstawie objektu podanego w parametrze.
	 */
	CEval(CEval &);

	//!Operator "="
	/*!
	 * Tworzy nowe drzewo wyrazen  na podstawie objektu podanego w parametrze.
	 */
	CEval &operator=(CEval &);

	//!Generuje drzewo wyrazenia na podstawie ciagu znakow
	/*!
	 * W parametrze przekazujemy wyrazenie jako ciag znakow.
	 */
	int Set(const char *);

	//!Generuje drzewo wyrazenia na podstawie ciagu znakow
	/*!
	 * W pierwszym parametrze przekazujemy wyrazenie.
	 * Ponadto tworzy zmienne lokalne o nazwach podanych w wektorze.
	 */
	int Set(const char *,vector<char*>&);

	//!Oblicza wartosc wyrazenia
	inline Type operator()();

	//!Oblicza wartosc wyrazenia
	/*!
	 * Ponadto przekazujemy w wektorze wartosci zmiennych zadeklarowanych w funkcji Set.
	 */
	Type operator()(vector<Type>&);

	//!Tworzy i dodaje zmienna globalna (do extlib)
	/*!
	 * W parametrach przekazujemy kolejno nazwe i wartosc poczatkowa zmiennej.
	 */
	inline int AddVar(const char*,Type);

	//!Zwraca adres do zmiennej globalnej (z extlib)
	inline Type *GetVarPtr(const char*);

	//!Usuwa zmienna globalna (do extlib)
	inline void DelVar(const char*);

	//!Wypisuje dostepne nazwy zmiennych/funkcji
	void PrintNameList() {cout <<stdlib.NameList(); cout<<extlib.NameList();}

};

#endif //_EVAL_H_