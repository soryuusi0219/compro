// https://github.com/soryuusi0219/compro/blob/main/library/graph/static_graph.hpp
#pragma once
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <numeric>
#include <type_traits>
#include <utility>
#include <vector>

namespace soryuusi {

using namespace std;

template<class T>
struct static_graph_edge{
  int to;
  T cost;
};

template<>
struct static_graph_edge<void>{
  int to;
};

template<class T = void>
struct static_graph{
  using edge = static_graph_edge<T>;
  using edge_iterator = typename vector<edge>::const_iterator;
  struct edge_range{
    edge_iterator l, r;
    edge_iterator begin() const{return l;}
    edge_iterator end() const{return r;}
  };
  struct vertex_iterator{
    edge_iterator i;
    int operator*() const{return i->to;}
    vertex_iterator& operator++(){++i; return *this;}
    bool operator!=(const vertex_iterator& rhs) const{return i != rhs.i;}
  };
  struct vertex_range{
    vertex_iterator l, r;
    vertex_iterator begin() const{return l;}
    vertex_iterator end() const{return r;}
  };

  int n;
  bool initialized = false;
  vector<int> start, from;
  vector<edge> es;
  static_graph(int n_ = 0) : n(n_) {}
  static_graph(int n_, int m) : n(n_) {from.reserve(m), es.reserve(m);}
  template<class I> requires (is_void_v<T> && is_convertible_v<I,int>)
  static_graph(const vector<vector<I>>& G) : static_graph(G.size()){
    build_from_adjacency(G,[](int v){return edge{v};});
  }
  template<class I, class U> requires (!is_void_v<T> && is_convertible_v<I,int> && is_convertible_v<U,T>)
  static_graph(const vector<vector<pair<I,U>>>& G) : static_graph(G.size()){
    build_from_adjacency(G,[](const auto& e){return edge{static_cast<int>(e.first),static_cast<T>(e.second)};});
  }
  void add_edge(int u, int v, bool undirected = false) requires is_void_v<T>{
    assert(!initialized);
    from.push_back(u), es.push_back({v});
    if(undirected) from.push_back(v), es.push_back({u});
  }
  template<class U = T> requires (!is_void_v<T> && is_convertible_v<U,T>)
  void add_edge(int u, int v, U w, bool undirected = false){
    assert(!initialized);
    const T cost = static_cast<T>(w);
    from.push_back(u), es.push_back({v,cost});
    if(undirected) from.push_back(v), es.push_back({u,cost});
  }
  void build(){
    if(initialized) return;
    start.assign(n+1,0);
    if(is_sorted(from.begin(),from.end())){
      for(int v : from) ++start[v+1];
      partial_sum(start.begin(),start.end(),start.begin());
    }else{
      for(int v : from) ++start[v];
      partial_sum(start.begin(),start.end(),start.begin());
      auto sorted = [&]{
        if constexpr (is_default_constructible_v<edge>) return vector<edge>(es.size());
        else return es;
      }();
      // In reverse insertion order, the end offsets become start offsets.
      for(int i = (int)es.size()-1; i >= 0; --i) sorted[--start[from[i]]] = move(es[i]);
      es = move(sorted);
    }
    vector<int>().swap(from);
    initialized = true;
  }
  edge_range operator[](int v) const{return {es.begin()+start[v],es.begin()+start[v+1]};}
  edge_range edges(int v) const{return (*this)[v];}
  vertex_range vertices(int v) const{return {{es.begin()+start[v]},{es.begin()+start[v+1]}};}
  int degree(int v) const{return start[v+1]-start[v];}
  int size() const{return n;}
  int edge_size() const{return es.size();}

private:
  template<class Rows, class Convert>
  void build_from_adjacency(const Rows& G, Convert convert){
    size_t m = 0;
    for(const auto& row : G) m += row.size();
    es.reserve(m);
    start.resize(n+1);
    for(int i = 0; i < n; ++i){
      for(const auto& e : G[i]) es.push_back(convert(e));
      start[i+1] = es.size();
    }
    initialized = true;
  }
};

namespace internal {

// Graph input is 1-indexed. The returned graph is 0-indexed.
template<bool Undirected, bool Reverse = false>
static_graph<> read_static_graph(auto& in, int n, int m){
  static_graph<> graph(n,m);
  for(int i = 0; i < m; ++i){
    int u, v;
    in >> u >> v;
    if constexpr (Reverse) swap(u,v);
    graph.add_edge(u-1,v-1,Undirected);
  }
  graph.build();
  return graph;
}

template<bool ParentList>
static_graph<> read_static_tree(auto& in, int n){
  if constexpr (!ParentList) return read_static_graph<true>(in,n,n-1);
  else {
    static_graph<> graph(n,n-1);
    for(int v = 1; v < n; ++v){
      int p;
      in >> p;
      graph.add_edge(v,p-1,true);
    }
    graph.build();
    return graph;
  }
}

}  // namespace internal

#define readg_static(G,n,m) auto G = ::soryuusi::internal::read_static_graph<true>(cin,(n),(m))
#define readgd_static(G,n,m) auto G = ::soryuusi::internal::read_static_graph<false>(cin,(n),(m))
#define readgdrev_static(G,n,m) auto G = ::soryuusi::internal::read_static_graph<false,true>(cin,(n),(m))
#define readt_static(G,n) auto G = ::soryuusi::internal::read_static_tree<false>(cin,(n))
#define readtp_static(G,n) auto G = ::soryuusi::internal::read_static_tree<true>(cin,(n))

}  // namespace soryuusi
