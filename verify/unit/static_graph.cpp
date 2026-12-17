#include <cassert>
#include <iostream>
#include <sstream>
#include <utility>
#include <vector>

#include "library/graph/static_graph.hpp"

struct NonDefaultCost{
  int value;
  explicit NonDefaultCost(int x) : value(x) {}
};

int main(){
  {
    std::istringstream cin("1 2 2 3 1 2 1 2 1 2 1 2");
    int vertices = 3, count = 2;
    readg_static(a,vertices++,count++);
    assert(vertices == 4 && count == 3 && a.size() == 3 && a.degree(1) == 2);
    readgd_static(b,2,1);
    assert(b.degree(0) == 1 && b.degree(1) == 0);
    readgdrev_static(c,2,1);
    assert(c.degree(0) == 0 && c.degree(1) == 1);
    readt_static(d,2);
    assert(d.degree(0) == 1 && d.degree(1) == 1);
    readtp_static(e,3);
    assert(e.degree(0) == 1 && e.degree(1) == 2 && e.degree(2) == 1);
  }
  soryuusi::static_graph graph(4,6);
  graph.add_edge(0,1,true);
  graph.add_edge(0,2,true);
  graph.add_edge(2,3,true);
  graph.build();
  std::vector<int> adjacent;
  for(int v : graph.vertices(0)) adjacent.push_back(v);
  assert(adjacent == std::vector<int>({1,2}));
  int edge_count = 0;
  for(auto e : graph[2]) edge_count += e.to == 0 || e.to == 3;
  assert(edge_count == 2);
  const auto& const_graph = graph;
  assert(const_graph.degree(0) == 2);
  assert(const_graph.degree(1) == 1);
  assert(const_graph.degree(2) == 2);
  assert(const_graph.degree(3) == 1);

  std::vector<std::vector<int>> adjacency0 = {{1,2},{2},{},{0}};
  soryuusi::static_graph from_adjacency(adjacency0);
  adjacent.clear();
  for(auto e : from_adjacency[0]) adjacent.push_back(e.to);
  assert(adjacent == adjacency0[0]);
  for(int v = 0; v < from_adjacency.size(); ++v)
    assert(from_adjacency.degree(v) == (int)adjacency0[v].size());

  std::vector<std::vector<std::pair<short,long long>>> adjacency = {
      {{1,3},{2,5}},{{2,4}},{},{}};
  soryuusi::static_graph<long long> weighted(adjacency);
  long long sum = 0;
  for(auto e : weighted.edges(0)) sum += e.cost;
  assert(sum == 8);
  adjacent.clear();
  for(int v : weighted.vertices(0)) adjacent.push_back(v);
  assert(adjacent == std::vector<int>({1,2}));
  weighted.build();
  const auto& const_weighted = weighted;
  assert(const_weighted.degree(0) == 2);
  assert(const_weighted.degree(1) == 1);
  assert(const_weighted.degree(2) == 0);
  assert(const_weighted.degree(3) == 0);

  soryuusi::static_graph<int> multigraph(3);
  multigraph.add_edge(0,0,7,true);
  multigraph.add_edge(0,1,3,true);
  multigraph.add_edge(0,1,5,true);
  multigraph.build();
  assert(multigraph.degree(0) == 4);
  assert(multigraph.degree(1) == 2);
  assert(multigraph.degree(2) == 0);

  soryuusi::static_graph<NonDefaultCost> unsorted(4);
  unsorted.add_edge(2,1,NonDefaultCost(11));
  unsorted.add_edge(0,3,NonDefaultCost(12));
  unsorted.add_edge(2,3,NonDefaultCost(13));
  unsorted.build();
  std::vector<int> costs;
  for(const auto& e : unsorted[2]) costs.push_back(e.cost.value);
  assert(costs == std::vector<int>({11,13}));
  assert(unsorted.start == std::vector<int>({0,1,1,3,3}));

  soryuusi::static_graph<> sorted(4);
  sorted.add_edge(0,3);
  sorted.add_edge(2,1);
  sorted.add_edge(2,0);
  sorted.build();
  adjacent.clear();
  for(int v : sorted.vertices(2)) adjacent.push_back(v);
  assert(adjacent == std::vector<int>({1,0}) && sorted.start == unsorted.start);

  std::cout << "static_graph: all tests passed\n";
}
