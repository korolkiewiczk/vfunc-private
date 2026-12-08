/*!
 * Program pokazowy biblioteki eval.cpp\n
 * Umozliwia obliczanie wartosci wyazen, tworzenie tabelki funkcji oraz calkowanie numeryczne
 */

#include <iostream>
#include <iomanip>
#include <string>
#include <cstdlib>
#include <cstdio>
#include "eval.cpp"

//do calkowania
#include "qf/qf.cpp"

using namespace std;

typedef double Typ;
//typedef int Typ;

//!Zwraca wartosc liczbowa okreslana w podanym na wejscie wyrazeniu
Typ ReadVal(CEval<Typ> &e)
{
	string w;
	getline(cin,w);
	e.Set(w.c_str());
	return e();
}

static CEval<Typ> *evalref;
//!Funkcja referencyna dla funkcji calkujacej
Typ qfref(Typ x)
{
	vector<Typ> xx(1);
	xx[0]=x;
	return (*evalref)(xx);
}


int main()
{
	//wypisz ciag poczatkowy
	cout << "Aby zakonczyc, wpisz exit.\nAby uzyskac pomoc, wpisz help.\n";

	string wyrazenie;
	int eqpos; //zmienna pomocnicza
	CEval<Typ> eval;
	evalref=&eval;

	//Mozna odkomentowac, aby zobaczyc ze dziala :)
	/*eval.AddVar("pi2",3.141592);
	cout << *eval.GetVarPtr("pi2")<< endl;
	eval.AddVar("pi2",3.141592*3.141592);
	cout << *eval.GetVarPtr("pi2")<< endl;
	eval.DelVar("pi2");
	cout << eval.GetVarPtr("pi2")<< endl;*/

	eval.AddVar("ans",0); //zmienna, w ktorej bedzie przechowywana ostatnio otrzymana wartosc

	//glowna petla programu
	while (1)
	{
		cout << ">";
		getline(cin,wyrazenie);
		if (wyrazenie=="exit") break;
		if (wyrazenie=="help")
		{
			cout <<"Lista dostepnych funkcji i zmiennych:\n";
			eval.PrintNameList();
			cout <<"Aby otrzymac tabelke wynikow wpisz table\n\
Aby obliczyc calke oznaczona z funkcji wpisz quad [medoda], gdzie metoda to:\n\
1-prostokatow\n\
2-trapezow\n\
3-simpsona (domyslne)\n\
4-newtona\n\
Piszac nazwa=wyrazenie tworzymy nowa zmienna o wartosci okreslonej w wyrazeniu\n";
		}
		else
		if (wyrazenie=="table")
		//tabelka wynikow
		{
			Typ x1,x2;
			wyrazenie="";
			int n;
			cout << "Podaj poczatkowa wartosc x: ";			x1=ReadVal(eval);
			cout << "Podaj koncowa wartosc x: ";			x2=ReadVal(eval);
			cout << "Podaj ilosc punktow: ";				n=(int)ReadVal(eval);
			cout << "Podaj obliczane wyrazenie: ";			getline(cin,wyrazenie);

			vector<char *> nstr(1);
			nstr[0]="x";

			eval.Set(wyrazenie.c_str(),nstr);
			CEval <Typ> e2;		//tylko by pokazac dzialanie operatora =
			e2=eval;			//pi2 bedzie niewidoczna

			vector<Typ> wart(1);
			cout << setw(8) << "x" << setw(8) << "|" <<setw(16) <<wyrazenie<< setw(8) << "|" << endl;
			cout << setw(8+8+16+8) << setfill('-') << '-' << setfill(' ') <<endl;
			for (int i=0; i<n; i++)
			{
				if (n==1) wart[0]=x1;
				else
				wart[0]=(x2-x1)/(n-1)*i+x1;
				cout << setw(8) << wart[0] << setw(8) << "|" << setw(16) << e2(wart) << setw(8) << "|" << endl;
			}
		}
		else
		if (wyrazenie.find("quad")!=wyrazenie.npos)
		//calkowanie
		{
			int metoda=3;
			if (wyrazenie.length()>=5)
			metoda=wyrazenie[5]-'0'; //jesli podany zostal parametr, to okresla on metode calkowania

			Typ a,b;
			int n;
			string s;
			cout << "Podaj lewy koniec przedzialu calkowania: ";	a=ReadVal(eval);
			cout << "Podaj prawy koniec przedzialu calkowania: ";	b=ReadVal(eval);
			cout << "Podaj ilosc wezlow: ";							n=(int)ReadVal(eval);
			cout << "Podaj nazwe zmiennej po ktorej nastapi calkowanie: "; getline(cin,s);
			cout << "Podaj calkowane wyrazenie: ";					getline(cin,wyrazenie);

			QF<Typ> calka;
			vector<char *> nstr(1);
			nstr[0]=(char*)s.c_str();

			eval.Set(wyrazenie.c_str(),nstr);

			switch(metoda)
			{
				case 1:
					cout << calka.Rect(a,b,n,qfref) << endl; break;
				case 2:
					cout << calka.Trapez(a,b,n,qfref) << endl; break;
				case 3:
					cout << calka.Simpson(a,b,n,qfref) << endl; break;
				case 4:
					cout << calka.Newton(a,b,n,qfref) << endl; break;
			}
		}
		else
		if ((eqpos=wyrazenie.find("="))!=wyrazenie.npos)
		//tworzymy nowa zmienna globalna, nadajac jej wartosc
		{
			string nazwa,wyraz;
			nazwa=wyrazenie.substr(0,eqpos);
			wyraz=wyrazenie.substr(eqpos+1);

			if (eval.Set(wyraz.c_str()))
			{
				Typ v=eval();
				eval.AddVar(nazwa.c_str(),v);
				cout << endl << nazwa.c_str() << " =\n\n      " << v << endl << endl << endl;
			}
		}
		else
		if (eval.Set(wyrazenie.c_str()))
		//na wejsciu znajduje sie wyrazenie do obliczenia
		{
			Typ ans=eval();
			cout << endl <<  "ans =\n\n      " << ans << endl << endl << endl;
			*eval.GetVarPtr("ans")=ans;
		}
	}

	return 1;
}