#include <bits/stdc++.h>

using namespace std;

vector<int> get_lpf(int n){
    vector<int> lpf(n+1,0);
    vector<int> primes;
    for(int i=2; i<=n; i++){
        if(lpf[i]==0){
            lpf[i]=i;
            primes.emplace_back(i);
        }
        for(int p: primes){
            if(p>lpf[i]) break;
            if(i*p>n) break;
            lpf[i*p]=p;
        }
    }
    return lpf;
}
