#include <algorithm>
#include <cassert>
#include <iostream>
#include <utility>
#include <vector>

#include "library/graph/bellman_ford.hpp"
#include "library/graph/chromatic_number.hpp"
#include "library/graph/chromatic_polynomial.hpp"
#include "library/graph/enumerate_cliques.hpp"
#include "library/graph/enumerate_cliques_small_n.hpp"
#include "library/graph/planar_graph.hpp"
#include "library/math/gf2.hpp"
#include "library/math/modint.hpp"
#include "library/tree/steiner_tree.hpp"

namespace {

void test_cliques_and_coloring() {
  soryuusi::EnumerateCliques<3> cliques(2);
  cliques.add_edge(0,1);
  std::vector<unsigned long> masks;
  cliques.solve([&](auto mask){masks.push_back(mask.to_ulong());});
  std::sort(masks.begin(),masks.end());
  assert((masks == std::vector<unsigned long>{1,2,3}));
  soryuusi::EnumerateCliques128 wide(128);
  wide.add_edge(0,127);
  int count = 0;
  wide.solve([&](__uint128_t mask){
    assert(mask);
    if((mask&(mask-1)) != 0) assert(mask == ((__uint128_t(1)<<127)|1));
    ++count;
  });
  assert(count == 129 && wide.weighted_sum(std::vector<int>(128,1)) == 129);

  soryuusi::chromaticnumber graph(20);
  for(int i = 0; i < 6; ++i) for(int j = 0; j < i; ++j) graph.add_edge(i,j);
  graph.add_edge(6,7);
  for(int i = 2; i < 6; ++i) for(int v : {6,7}) graph.add_edge(v,i);
  const int options[][3] = {{33,18,7},{61,49,6},{59,57,8},{33,18,7},{59,49,6},{63,57,8}};
  for(int k = 0; k < 6; ++k){
    auto [x,y,v] = options[k];
    int a = 8+2*k, b = a+1;
    for(int i = 0; i < 6; ++i){
      if(!(x>>i&1)) graph.add_edge(a,i);
      if(!(y>>i&1)) graph.add_edge(b,i);
    }
    graph.add_edge(a,b);
    graph.add_edge(a,6);
    if(v < 8) graph.add_edge(b,v);
  }
  assert(graph.color() == 6);
  const std::vector<std::vector<int>> edge{{1},{0}};
  const auto p = soryuusi::chromatic_polynomial<soryuusi::static_modint<2>>(edge);
  assert(p.size() == 3 && p[0] == 0 && p[1] == 1 && p[2] == 1);
  using Field = soryuusi::GF2<8>;
  const std::vector<std::vector<int>> triangle{{1,2},{0,2},{0,1}};
  assert((soryuusi::chromatic_polynomial<Field>(triangle) == std::vector<Field>{0,0,1,1}));
}

void test_steiner_tree() {
  soryuusi::steiner_tree<int> tree(4);
  tree.add_edge(3,2,1,false);
  tree.add_edge(2,0,0,false);
  tree.add_edge(1,2,0,false);
  auto [cost,edges] = tree.solve({0,1,3});
  std::sort(edges.begin(),edges.end());
  assert((cost == 1 && edges == std::vector<std::tuple<int,int,int>>{{1,2,0},{2,0,0},{3,2,1}}));
}

void test_planar_graph() {
  std::vector<std::pair<long long,long long>> points{{0,0},{4,0},{4,3},{0,3}};
  soryuusi::planar_graph<long long> graph(points);
  graph.add_edge(0,1);
  graph.add_edge(1,2);
  graph.add_edge(2,3);
  graph.add_edge(3,0);
  assert(graph.build() == 2);
  assert(graph.detect_domain({2,1}) >= 0);
  assert(graph.detect_domain({5,1}) == -1);
  auto areas = graph.get_areas();
  assert(std::find(areas.begin(),areas.end(),24) != areas.end());
  assert(std::find(areas.begin(),areas.end(),-24) != areas.end());

  soryuusi::planar_graph<long long> divided({{0,0},{2,0},{4,0},{0,2},{2,2},{4,2}});
  for(auto [u,v] : std::vector<std::pair<int,int>>{{0,1},{1,2},{2,5},{5,4},{4,3},{3,0},{1,4}}) divided.add_edge(u,v);
  assert(divided.build() == 3);
  assert(divided.get_areas() == std::vector<long long>({8,8,-16}));
  assert(divided.detect_domain({1,1}) >= 0 && divided.detect_domain({3,1}) >= 0);
  assert(divided.detect_domain({1,1}) != divided.detect_domain({3,1}));
}

}  // namespace

int main() {
  test_planar_graph();
  test_cliques_and_coloring();
  test_steiner_tree();
  std::cout << "graph_misc: all tests passed\n";
}
