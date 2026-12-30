#include "../yazilim/MINO_C3/app.cpp"
#include <iostream>
#include <string>
int main(){std::string w;while(std::getline(std::cin,w)){Profile f;PetState p;Learn::Brain b;std::cout<<(SyncProfile::decode(w.c_str(),f,p,b)?"1\n":"0\n");}}
