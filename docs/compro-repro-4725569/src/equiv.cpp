#include "library/math/bitmatrix.hpp"
#include "library/math/convolution_bit_xor_general.hpp"
#include <random>
#include <iostream>
#include <numeric>
#include <algorithm>
using namespace std;
using M=soryuusi::BitMatrix;
int main(){
  mt19937 gen(20261217);
  int checks=0;
  for(int n:{0,1,2,3,4,5,6,7,8,9,10,15,31,63,64,65,127,128,129,191,192,193,256}){
    int tests=n<=4?(1<<(n*n)):n<=31?100:9;
    for(int bits=0;bits<tests;++bits){
      M a(n,n);
      for(int i=0;i<n;++i)for(int j=0;j<n;++j)a.set(i,j,n<=4?((bits>>(i*n+j))&1):(gen()&1));
      auto x=a.lu_decompose();
      vector<int>p(n);iota(p.begin(),p.end(),0);bool ok=true;int swaps=0;
      for(int i=0;i<n;++i){
         int z=i;while(z<n&&!a.get(z,i))++z;
         if(z==n){ok=false;break;}
         if(z!=i){++swaps;swap(p[i],p[z]);a.swap_rows(i,z);}
         for(int j=i+1;j<n;j++)if(a.get(j,i))for(int k=i+1;k<n;k++)if(a.get(i,k))a.flip(j,k);
      }
      if(!(a==x.matrix)||p!=x.permutation||x.swap_count!=swaps||x.invertible!=ok)return 1;
      ++checks;
    }
  }
  cout<<"LU "<<checks<<" OK\n";
  for(int z=0;z<1000;z++){
    int n=gen()%512+1,m=gen()%512+1;
    vector<int>a(n),b(m);for(int&x:a)x=int(gen()%7)-3;for(int&x:b)x=int(gen()%7)-3;
    auto c=soryuusi::convolution_bitxor_general(a,b);
    int k=1;while(k<max(n,m))k*=2;vector<int>d(k);
    for(int i=0;i<n;i++)for(int j=0;j<m;j++)d[i^j]+=a[i]*b[j];
    if(c!=d)return 2;
  }
  cout<<"XOR 1000 OK\n";
}
