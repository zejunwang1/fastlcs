/**
 * Copyright (c) 2023-present, Zejun Wang.
 * All rights reserved.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#ifndef LCS_H
#define LCS_H

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "flat_hash_map/unordered_map.hpp"

namespace lcs {

typedef unsigned char byte_t;

struct seq { int a, b, l; };

struct pair {
  int a, b;
  std::shared_ptr<pair> prev;
  pair(int a, int b, std::shared_ptr<pair> prev = nullptr)
    : a(a), b(b), prev(std::move(prev)) {}
};

static inline void err(const char* fn, const int ln, const char* msg) {
  std::fprintf(stderr, "%s [%d]: %s", fn, ln, msg);
  std::exit(1);
}

static inline void set_result(seq* s, int a, int b, int l) noexcept {
  s->a = a;
  s->b = b;
  s->l = l;
}

// Dynamic Programming for Finding the Length of Longest Common Subsequence
// Time Complexity O(mn)
// Space Complexity O(min(m,n))
template <typename T>
int lcs_len_dp_impl(const T* a, int n, const T* b, int m) {
  if (n < m)
    return lcs_len_dp_impl <T> (b, m, a, n);
  if (m == 0)
    return 0;
  // trim off the matching items at the beginning
  int prefix = 0, suffix = 0;
  while (m > 0 && *a == *b) {
    ++prefix;
    ++a;
    ++b;
    --n;
    --m;
  }
  // trim off the matching items at the end
  while (m > 0 && a[n - 1] == b[m - 1]) {
    ++suffix;
    --n;
    --m;
  }
  if (m == 0)
    return prefix + suffix;
  // search for array b in array a
  int p = std::search(a, a + n, b, b + m) - a;
  if (p != n)
    return m + prefix + suffix;
  if (m == 1)
    return prefix + suffix;
  // dynamic programming
  int* dp = (int*) malloc((m + 1) * sizeof(int));
  if (! dp)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  memset(dp, 0, (m + 1) * sizeof(int));
#ifdef DP_FORWARD
  int temp, top_left;
  for (int i = 1; i <= n; ++i) {
    top_left = 0;
    for (int j = 1; j <= m; ++j) {
      temp = dp[j];
      if (a[i - 1] == b[j - 1]) {
        dp[j] = top_left + 1;
        if (dp[j] == m) {
          // return result
          // free memory allocated by malloc
          free(dp);
          return m + prefix + suffix;
        }
      } else
        dp[j] = std::max(dp[j], dp[j - 1]);
      top_left = temp;
    }
  }
  temp = dp[m] + prefix + suffix;
#else
  int temp, bottom_right;
  for (int i = n - 1; i >= 0; --i) {
    bottom_right = 0;
    for (int j = m - 1; j >= 0; --j) {
      temp = dp[j];
      if (a[i] == b[j]) {
        dp[j] = bottom_right + 1;
        if (dp[j] == m) {
          // return result
          // free memory allocated by malloc
          free(dp);
          return m + prefix + suffix;
        }
      } else
        dp[j] = std::max(dp[j], dp[j + 1]);
      bottom_right = temp;
    }
  }
  temp = *dp + prefix + suffix;
#endif
  // free memory allocated by malloc
  free(dp);
  return temp;
}

// Hunt-Szymanski Algorithm for Finding the Length of Longest Common Subsequence
// Faster than Dynamic Programming on average
// Time Complexity O((r + m)*logm)
//   r is the total number of all matching pairs (i.e., pairs (i, j) such that a[i] == b[j])
// Space Complexity O(min(m,n))
template <typename T>
int lcs_len_hunt_szymanski_impl(const T* a, int n, const T* b, int m) {
  if (n < m)
    return lcs_len_hunt_szymanski_impl <T> (b, m, a, n);
  if (m == 0)
    return 0;
  int prefix = 0, suffix = 0;
  // trim off the matching items at the beginning
  while (m > 0 && *a == *b) {
    ++prefix;
    ++a;
    ++b;
    --n;
    --m;
  }
  // trim off the matching items at the end
  while (m > 0 && a[n - 1] == b[m - 1]) {
    ++suffix;
    --n;
    g-m;
  }
  if (m == 0)
    return prefix + suffix;
  // search for array b in array a
  int k = std::search(a, a + n, b, b + m) - a;
  if (k != n)
    return m + prefix + suffix;
  if (m == 1)
    return prefix + suffix;
  ska::unordered_map<T, std::vector<int>> ska_map;
#ifdef HUNT_SZYMANSKI_MAP_VALUE_RESERVE
  k = (HUNT_SZYMANSKI_MAP_VALUE_RESERVE == 1) ? 64 : HUNT_SZYMANSKI_MAP_VALUE_RESERVE;
  for (int i = m - 1; i >= 0; --i) {
    auto& vec = ska_map[b[i]];
    if (vec.empty())
      vec.reserve(k);
    vec.push_back(i);
  }
#else
  for (int i = m - 1; i >= 0; --i)
    ska_map[b[i]].push_back(i);
#endif
  // longest increasing subsequence
#ifdef HUNT_SZYMANSKI_LIS_VECTOR
  std::vector<int> v;
  v.reserve(std::min(m, 4096));
  for (const auto& val : a) {
    auto iter = ska_map.find(val);
    if (iter != ska_map.end()) {
      for (int index : iter->second) {
        if (v.empty() || v.back() < index)
          v.push_back(index);
        else
          *std::lower_bound(v.begin(), v.end(), index) = index;
      }
    }
  }
  return prefix + suffix + v.size();
#else
  k = 0;
  int* s = (int*) malloc(m * sizeof(int));
  if (! s)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  for (const auto& val : a) {
    auto iter = ska_map.find(val);
    if (iter != ska_map.end()) {
      for (int index : iter->second) {
        if (k == 0 || index > s[k - 1])
          s[k++] = index;
        else
          *std::lower_bound(s, s + k, index) = index;
      }
    }
  }
  // free memory allocated by malloc
  free(s);
  return prefix + suffix + k;
#endif
}

// Dynamic Programming for Determining the Positions of Longest Common Subsequence
// Time Complexity O(mn)
// Space Complexity O(mn)
template <typename T>
seq* lcs_dp_impl(const T* a, int n, const T* b, int m, int& size) {
  if (n < m) {
    auto result = lcs_dp_impl <T> (b, m, a, n, size);
    for (int i = 0; i < size; ++i)
      std::swap(result[i].a, result[i].b);
    return result;
  }
  size = 0;
  if (m == 0)
    return nullptr;
  int prefix = 0, suffix = 0;
  // trim off the matching items at the beginning
  while (m > 0 && *a == *b) {
    ++prefix;
    ++a;
    ++b;
    --n;
    --m;
  }
  // trim off the matching items at the end
  while (m > 0 && a[n - 1] == b[m - 1]) {
    ++suffix;
    --n;
    --m;
  }
  if (m == 0) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix, suffix);
    return result;
  }
  // search for array b in array a
  int p = std::search(a, a + n, b, b + m) - a;
  if (p != n) {
    seq* result = (seq*) malloc(3 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    set_result(result + size++, prefix + p, prefix, m);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix + m, suffix);
    return result;
  }
  if (m == 1) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix + m, suffix);
    return result;
  }
  // dynamic programming
  size_t rows = n + 1, cols = m + 1;
  int* dp = (int*) malloc(rows * cols * sizeof(int));
  if (!dp)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
#define DP(i, j) dp[cols * i + j]
#ifdef DP_FORWARD
  memset(dp, 0, cols * sizeof(int));
  int i, j;
  for (i = 1; i <= n; ++i)
    DP(i, 0) = 0;
  for (i = 1; i <= n; ++i) {
    for (j = 1; j <= m; ++j) {
      if (a[i - 1] == b[j - 1]) {
        DP(i, j) = DP(i - 1, j - 1) + 1;
        if (DP(i, j) == m)  // terminate the loop
          goto done;
      } else
        DP(i, j) = std::max(DP(i, j - 1), DP(i - 1, j));
    }
  }
done:
  i = std::min(i, n);
  j = std::min(j, m);
  int len = DP(i, j);
  if (len == 0) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix + m, suffix);
    // free memory allocated by malloc
    free(dp);
    return result;
  }
  // find the positions of common subsequence
  seq* result = (seq*) malloc((len + 2) * sizeof(seq));
  if (! result)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  if (prefix > 0)
    set_result(result + size++, 0, 0, prefix);
  int x = -1, y = -1, k1 = 0, k2 = 0;
  len = 0;
  while (k1 < i && k2 < j) {
    if (a[k1] == b[k2]) {
      if (x == -1) {
        x = k1;
        y = k2;
      }
      ++len;
      ++k1;
      ++k2;
    } else {
      if (x != -1) {
        set_result(result + size++, prefix + x, prefix + y, len);
        len = 0;
        x = -1;
      }
      if (DP(k1 + 1, k2 + 1) == DP(k1 + 1, k2))
        ++k2;
      else
        ++k1;
    }
  }
#else
  memset(dp + cols * n, 0, cols * sizeof(int));
  int i, j;
  for (i = 0; i < n; ++i)
    DP(i, m) = 0;
  for (i = n - 1; i >= 0; --i) {
    for (j = m - 1; j >= 0; --j) {
      if (a[i] == b[j]) {
        DP(i, j) = DP(i + 1, j + 1) + 1;
        if (DP(i, j) == m)  // terminate the loop
          goto done;
      } else
        DP(i, j) = std::max(DP(i, j + 1), DP(i + 1, j));
    }
  }
done:
  i = std::max(i, 0);
  j = std::max(j, 0);
  int len = DP(i, j);
  if (len == 0) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix + m, suffix);
    // free memory allocated by malloc
    free(dp);
    return result;
  }
  // find the positions of common subsequence
  seq* result = (seq*) malloc((len + 2) * sizeof(seq));
  if (! result)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  if (prefix > 0)
    set_result(result + size++, 0, 0, prefix);
  int x = n, y = m;
  len = 0;
  while (i < n && j < m) {
    if (a[i] == b[j]) {
      if (x == n) {
        x = i;
        y = j;
      }
      ++len;
      ++i;
      ++j;
    } else {
      if (x != n) {
        set_result(result + size++, prefix + x, prefix + y, len);
        len = 0;
        x = n;
      }
      if (DP(i, j) == DP(i, j + 1))
        ++j;
      else
        ++i;
    }
  }
#endif
  if (len > 0)
    set_result(result + size++, prefix + x, prefix + y, len);
  if (suffix > 0)
    set_result(result + size++, prefix + n, prefix + m, suffix);
#undef DP
  // free memory allocated by malloc
  free(dp);
  return result;
}

// Hunt-Szymanski Algorithm for Determining the Positions of Longest Common Subsequence
// Time Complexity O((r + m)*logm)
//   r is the total number of all matching pairs (i.e., pairs (i, j) such that a[i] == b[j])
// Space Complexity O(min(m,n))
template <typename T>
seq* lcs_hunt_szymanski_impl(const T* a, int n, const T* b, int m, int& size) {
  if (n < m) {
    auto result = lcs_hunt_szymanski_impl <T> (b, m, a, n, size);
    for (int i = 0; i < size; ++i)
      std::swap(result[i].a, result[i].b);
    return result;
  }
  size = 0;
  if (m == 0)
    return nullptr;
  int prefix = 0, suffix = 0;
  // trim off the matching items at the beginning
  while (m > 0 && *a == *b) {
    ++prefix;
    ++a;
    ++b;
    --n;
    --m;
  }
  // trim off the matching items at the end
  while (m > 0 && a[n - 1] == b[m - 1]) {
    ++suffix;
    --n;
    --m;
  }
  if (m == 0) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix, suffix);
    return result;
  }
  // search for array b in array a
  int k = std::search(a, a + n, b, b + m) - a;
  if (k != n) {
    seq* result = (seq*) malloc(3 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    set_result(result + size++, prefix + k, prefix, m);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix + m, suffix);
    return result;
  }
  if (m == 1) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix + m, suffix);
    return result;
  }
  ska::unordered_map<T, std::vector<int>> ska_map;
#ifdef HUNT_SZYMANSKI_MAP_VALUE_RESERVE
  k = (HUNT_SZYMANSKI_MAP_VALUE_RESERVE == 1) ? 64 : HUNT_SZYMANSKI_MAP_VALUE_RESERVE;
  for (int i = m - 1; i >= 0; --i) {
    auto& vec = ska_map[b[i]];
    if (vec.empty())
      vec.reserve(k);
    vec.push_back(i);
  }
#else
  for (int i = m - 1; i >= 0; --i)
    ska_map[b[i]].push_back(i);
#endif
  // longest increasing subsequence
  k = std::min(m, 4096);
#ifdef HUNT_SZYMANSKI_FLATTEN_PAIRS
  std::vector<std::pair<int, int>> matches;
  matches.reserve(k);
  for (int i = 0; i < n; ++i) {
    auto iter = ska_map.find(a[i]);
    if (iter == ska_map.end())
      continue;
    for (int j : iter->second)
      matches.emplace_back(i, j);
  }
  int p = matches.size();
  if (p == 0)
    return nullptr;
  if (k > p)  
    k = p;
  std::vector<int> v, trace, parent;
  v.reserve(k);
  trace.reserve(k);
  parent.reserve(p);
  for (int i = 0; i < p; ++i) {
    int j = matches[i].second;
    auto len = v.size();
    if (len == 0) {
      parent[i] = -1;
      v.push_back(j);
      trace.push_back(i);
      continue;
    }
    if (j > v[len - 1]) {
      parent[i] = trace[len - 1];
      v.push_back(j);
      trace.push_back(i);
      continue;
    }
    auto it = std::lower_bound(v.begin(), v.end(), j);
    if (j < *it) {
      *it = j;
      k = it - v.begin();
      parent[i] = (k == 0) ? -1 : trace[k - 1];
      trace[k] = i;
    }
  }
  // backtracking
  p = v.size();
  seq* result = (seq*) malloc((p + 2) * sizeof(seq));
  if (! result)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  if (suffix > 0)
    set_result(result + size++, prefix + n, prefix + m, suffix);
  int l = 1, cur = trace[p - 1], x = matches[cur].first - 1, y = matches[cur].second - 1;
  for (cur = parent[cur]; cur != -1; cur = parent[cur]) {
    if (x == matches[cur].first && y == matches[cur].second) {
      --x;
      --y;
      ++l;
      continue;
    }
    set_result(result + size++, x + 1, y + 1, l);
    x = matches[cur].first - 1;
    y = matches[cur].second - 1;
    l = 1;
  }
#else
  std::vector<int> v;
  std::vector<std::shared_ptr<pair>> chains;
  v.reserve(k);
  chains.reserve(k);
  for (int i = 0; i < n; ++i) {
    auto iter = ska_map.find(a[i]);
    if (iter == ska_map.end())
      continue;
    for (int j : iter->second) {
      auto len = v.size();
      if (len == 0) {
        chains.push_back(std::make_shared<pair>(i, j, nullptr));
        v.push_back(j);
        continue;
      }
      if (j > v[len - 1]) {
        chains.push_back(std::make_shared<pair>(i, j, chains[len - 1]));
        v.push_back(j);
        continue;
      }
      auto it = std::lower_bound(v.begin(), v.end(), j);
      if (j < *it) {
        *it = j;
        k = it - v.begin();
        std::shared_ptr<pair> prev = (k == 0) ? nullptr : chains[k - 1];
        chains[k] = std::make_shared<pair>(i, j, prev);
      }
    }
  }
  // backtracking
  if (chains.empty())
    return nullptr;
  seq* result = (seq*) malloc((chains.size() + 2) * sizeof(seq));
  if (! result)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  if (suffix > 0)
    set_result(result + size++, prefix + n, prefix + m, suffix);
  auto node = chains.back();
  int x = node->i - 1, y = node->j - 1, l = 1;
  for (node = node->prev; node != nullptr; node = node->prev){
    if (x == node->i && y == node->j) {
      --x;
      --y;
      ++l;
      continue;
    }
    set_result(result + size++, x + 1, y + 1, l);
    x = node->i - 1;
    y = node->j - 1;
    l = 1;
  }
#endif
  set_result(result + size++, x + 1, y + 1, l);
  if (prefix > 0)
    set_result(result + size++, 0, 0, prefix);
  std::reverse(result, result + size);
  return result;
}

template <typename T>
void hirschberg_left(const T* a, int n, const T* b, int m, int* dp) {
  int temp, top_left;
  for (int i = 1; i <= n; ++i) {
    top_left = 0;
    for (int j = 1; j <= m; ++j) {
      temp = dp[j];
      if (a[i - 1] == b[j - 1]) {
        dp[j] = top_left + 1;
        if (dp[j] == m)
          return;
      }
      else
        dp[j] = std::max(dp[j], dp[j - 1]);
      top_left = temp;
    }
  }
}

template <typename T>
void hirschberg_right(const T* a, int n, const T* b, int m, int* dp) {
  int temp, bottom_right;
  for (int i = n - 1; i >= 0; --i) {
    bottom_right = 0;
    for (int j = m - 1; j >= 0; --j) {
      temp = dp[j];
      if (a[i] == b[j]) {
        dp[j] = bottom_right + 1;
        if (dp[j] == m)
          return;
      } else
        dp[j] = std::max(dp[j], dp[j + 1]);
      bottom_right = temp;
    }
  }
}

template <typename T>
void hirschberg_recursive(
    const T* a, int a_start, int n, 
    const T* b, int b_start, int m,
    int* left, int* right, int* match, int& num
) {
  if (m == 0)
    return;
#ifndef HIRSCHBERG_FIND
  if (m > n) {
    // search for array a in array b
    int p = std::search(b + b_start, b + b_start + m, a + a_start, a + a_start + n) - b;
    if (p != b_start + m) {
      match[num++] = a_start;
      match[num++] = p;
      match[num++] = n;
      return;
    }
    if (n == 1)
      return;
  } else {
    // search for array b in array a
    int p = std::search(a + a_start, a + a_start + n, b + b_start, b + b_start + m) - a;
    if (p != a_start + n) {
      match[num++] = p;
      match[num++] = b_start;
      match[num++] = m;
      return;
    }
    if (m == 1)
      return;
  }
#else
  if (n == 1) {
    int p = std::find(b + b_start, b + b_start + m, *(a + a_start)) - b;
    if (p != b_start + m) {
      match[num++] = a_start;
      match[num++] = p;
    }
    return;
  }
  if (m == 1) {
    int p = std::find(a + a_start, a + a_start + n, *(b + b_start)) - a;
    if (p != a_start + n) {
      match[num++] = p;
      match[num++] = b_start;
    }
    return;
  }
#endif
  int middle = n / 2;
  hirschberg_left <T> (a + a_start, middle, b + b_start, m, left);
  hirschberg_right <T> (a + a_start + middle, n - middle, b + b_start, m, right);
  int split = 0, sum = 0, temp = 0;
  for (int j = 0; j <= m; ++j) {
    sum = left[j] + right[j];
    if (sum > temp) {
      temp = sum;
      split = j;
    }
    left[j] = 0;
    right[j] = 0;
  }
  hirschberg_recursive <T> (
    a, a_start, middle, b, b_start, split, left, right, match, num
  );
  hirschberg_recursive <T> (
    a, a_start + middle, n - middle, b, b_start + split, m - split, left, right, match, num
  );
}

// Hirschberg Algorithm for Determining the Positions of Longest Common Subsequence
// Time Complexity O(mn)
// Space Complexity O(min(m, n))
template <typename T>
seq* lcs_hirschberg_impl(const T* a, int n, const T* b, int m, int& size) {
  if (n < m) {
    auto result = lcs_hirschberg_impl <T> (b, m, a, n, size);
    for (int i = 0; i < size; ++i)
      std::swap(result[i].a, result[i].b);
    return result;
  }
  size = 0;
  if (m == 0)
    return nullptr;
  int prefix = 0, suffix = 0;
  // trim off the matching items at the beginning
  while (m > 0 && *a == *b) {
    ++prefix;
    ++a;
    ++b;
    --n;
    --m;
  }
  // trim off the matching items at the end
  while (m > 0 && a[n - 1] == b[m - 1]) {
    ++suffix;
    --n;
    --m;
  }
  if (m == 0) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix, suffix);
    return result;
  }
  // search for array b in array a
  int p = std::search(a, a + n, b, b + m) - a;
  if (p != n) {
    seq* result = (seq*) malloc(3 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    set_result(result + size++, prefix + p, prefix, m);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix + m, suffix);
    return result;
  }
  if (m == 1) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix + m, suffix);
    return result;
  }
  int* left = (int*) malloc((m + 1) * sizeof(int));
  int* right = (int*) malloc((m + 1) * sizeof(int));
#ifndef HIRSCHBERG_FIND
  int* match = (int*) malloc((m * 3) * sizeof(int));
#else
  int* match = (int*) malloc((m * 2) * sizeof(int));
#endif
  if (! left || ! right || ! match)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  memset(left, 0, (m + 1) * sizeof(int));
  memset(right, 0, (m + 1) * sizeof(int));
  int num = 0;
  hirschberg_recursive <T> (a, 0, n, b, 0, m, left, right, match, num);
  if (num == 0) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, prefix + n, prefix + m, suffix);
    // free memory allocated by malloc
    free(left);
    free(right);
    free(match);
    return result;
  }
#ifndef HIRSCHBERG_FIND
  seq* result = (seq*) malloc((int)(num / 3 + 2) * sizeof(seq));
  if (! result)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  if (prefix > 0)
    set_result(result + size++, 0, 0, prefix);
  int l = match[2], x = match[0] + l, y = match[1] + l;
  for (int i = 3; i < num; i += 3) {
    int k = match[i + 2];
    if (x == match[i] && y == match[i + 1]) {
      x += k;
      y += k;
      l += k;
      continue;
    }
    set_result(result + size++, prefix + x - l, prefix + y - l, l);
    x = match[i] + l;
    y = match[i + 1] + l;
    l = k;
  }
#else
  seq* result = (seq*) malloc((int)(num / 2 + 2) * sizeof(seq));
  if (! result)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  if (prefix > 0)
    set_result(result + size++, 0, 0, prefix);
  int l = 1, x = match[0] + 1, y = match[1] + 1;
  for (int i = 2; i < num; i += 2) {
    if (x == match[i] && y == match[i + 1]) {
      ++x;
      ++y;
      ++l;
      continue;
    }
    set_result(result + size++, prefix + x - l, prefix + y - l, l);
    x = match[i] + 1;
    y = match[i + 1] + 1;
    l = 1;
  }
#endif
  set_result(result + size++, prefix + x - l, prefix + y - l, l);
  if (suffix > 0)
    set_result(result + size++, prefix + n, prefix + m, suffix);
  // free memory allocated by malloc
  free(left);
  free(right);
  free(match);
  return result;
}

template <typename T>
void snake(
    const T* a, int a_start, int a_end,
    const T* b, int b_start, int b_end,
    int* down, int* up, seq* result, int& size
) {
  int n = a_end - a_start;
  int m = b_end - b_start;
  int d_max = (m + n + 1) / 2;
  int len = d_max * 2;
  memset(down, -1, len * sizeof(int));
  memset(up, -1, len * sizeof(int));
  down[d_max + 1] = 0;
  up  [d_max + 1] = 0;
  int delta = n - m;
  bool front = (delta % 2 != 0);
  int x = 0, y = 0, d1 = 0, d2 = 0, u1 = 0, u2 = 0, k1 = 0, k2 = 0;
  for (int d = 0; d < d_max; ++d) {
    // walk the front path one step
    for (int k = -d + d1; k <= d - d2; k += 2) {
      k1 = d_max + k;
      if (k == -d || (k != d && down[k1 - 1] < down[k1 + 1]))
        x = down[k1 + 1];
      else
        x = down[k1 - 1] + 1;
      y = x - k;
      while (x < n && y < m && a[a_start + x] == b[b_start + y]) {
        ++x;
        ++y;
      }
      down[k1] = x;
      if (x > n) { 
        d2 += 2; 
        continue; 
      }
      if (y > m) { 
        d1 += 2; 
        continue; 
      }
      if (front) {
        k2 = d_max + delta - k;
        if (k2 >= 0 && k2 < len && x >= n - up[k2]) {
          shortest_edit_script <T> (
              a, a_start, a_start + x, 
              b, b_start, b_start + y, 
              down, up, result, size
          );
          shortest_edit_script <T> (
              a, a_start + x, a_end, 
              b, b_start + y, b_end, 
              down, up, result, size
          );
          return;
        }
      }
    }
    // walk the reverse path one step
    for (int k = -d + u1; k <= d - u2; k += 2) {
      k2 = d_max + k;
      if (k == -d || (k != d && up[k2 - 1] < up[k2 + 1]))
        x = up[k2 + 1];
      else
        x = up[k2 - 1] + 1;
      y = x - k;
      while (x < n && y < m && a[a_end - x - 1] == b[b_end - y - 1]) {
        ++x;
        ++y;
      }
      up[k2] = x;
      if (x > n) { 
        u2 += 2; 
        continue; 
      }
      if (y > m) { 
        u1 += 2; 
        continue; 
      }
      if (! front) {
        k1 = d_max + delta - k;
        if (k1 >= 0 && k1 < len && down[k1] >= n - x) {
          x = down[k1];
          y = x + k - delta;
          shortest_edit_script <T> (
              a, a_start, a_start + x, 
              b, b_start, b_start + y, 
              down, up, result, size
          );
          shortest_edit_script<T>(
              a, a_start + x, a_end, 
              b, b_start + y, b_end, 
              down, up, result, size
          );
          return;
        }
      }
    }
  }
}

template <typename T>
void shortest_edit_script(
    const T* a, int a_start, int a_end,
    const T* b, int b_start, int b_end,
    int* down, int* up, seq* result, int& size
) {
  if (a_start == a_end || b_start == b_end)
    return;
  int prefix = 0, suffix = 0;
  // trim off the matching items at the beginning
  while (a_start < a_end && b_start < b_end && a[a_start] == b[b_start]) {
    ++prefix;
    ++a_start;
    ++b_start;
  }
  // trim off the matching items at the end
  while (a_start < a_end && b_start < b_end && a[a_end - 1] == b[b_end - 1]) {
    ++suffix;
    --a_end;
    --b_end;
  }
  if (prefix > 0)
    set_result(result + size++, a_start - prefix, b_start - prefix, prefix);
  int n = a_end - a_start, m = b_end - b_start;
  if (n == 0 || m == 0) {
    if (suffix > 0)
      set_result(result + size++, a_end, b_end, suffix);
    return;
  }
  if (m > n) {
    // search for array a in array b
    int p = std::search(b + b_start, b + b_end, a + a_start, a + a_end) - b;
    if (p != b_end) {
      set_result(result + size++, a_start, p, n);
      if (suffix > 0)
        set_result(result + size++, a_end, b_end, suffix);
      return;
    }
    if (n == 1) {
      if (suffix > 0)
        set_result(result + size++, a_end, b_end, suffix);
      return;
    }
  } else {
    // search for array b in array a
    int p = std::search(a + a_start, a + a_end, b + b_start, b + b_end) - a;
    if (p != a_end) {
      set_result(result + size++, p, b_start, m);
      if (suffix > 0)
        set_result(result + size++, a_end, b_end, suffix);
      return;
    }
    if (m == 1) {
      if (suffix > 0)
        set_result(result + size++, a_end, b_end, suffix);
      return;
    }
  }
  snake <T> (a, a_start, a_end, b, b_start, b_end, down, up, result, size);
}

// Myers Diff Algorithm for Determining the Positions of Longest Common Subsequence
template <typename T>
seq* lcs_myers_impl(const T* a, int n, const T* b, int m, int& size) {
  if (n < m) {
    auto result = lcs_myers_impl(b, m, a, n, size);
    for (int i = 0; i < size; ++i)
      std::swap(result[i].a, result[i].b);
    return result;
  }
  size = 0;
  if (m == 0)
    return nullptr;
  int prefix = 0, suffix = 0;
  // trim off the matching items at the beginning
  while (prefix < m && a[prefix] == b[prefix])
    ++prefix;
  // trim off the matching items at the end
  while (m > prefix && a[n - 1] == b[m - 1]) {
    ++suffix;
    --n;
    --m;
  }
  if (m == prefix) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, n, m, suffix);
    return result;
  }
  // search for array b in array a
  int p = std::search(a + prefix, a + n, b + prefix, b + m) - a;
  if (p != n) {
    seq* result = (seq*) malloc(3 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    set_result(result + size++, p, prefix, m - prefix);
    if (suffix > 0)
      set_result(result + size++, n, m, suffix);
    return result;
  }
  if (m == prefix + 1) {
    seq* result = (seq*) malloc(2 * sizeof(seq));
    if (! result)
      err(__FILE__, __LINE__, "memory reallocation failed\n");
    if (prefix > 0)
      set_result(result + size++, 0, 0, prefix);
    if (suffix > 0)
      set_result(result + size++, n, m, suffix);
    return result;
  }
  int o = n - prefix + m - prefix + 1;
  int* down = (int*) malloc((o * 2) * sizeof(int));
  if (! down)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  seq* result = (seq*) malloc((m - prefix + 2) * sizeof(seq));
  if (! result)
    err(__FILE__, __LINE__, "memory reallocation failed\n");
  if (prefix > 0)
    set_result(result + size++, 0, 0, prefix);
  int* up = down + o;
  snake <T> (a, prefix, n, b, prefix, m, down, up, result, size);
  if (suffix > 0)
    set_result(result + size++, n, m, suffix);
  // free memory allocated by malloc
  free(down);
  return result;
}

// Dynamic Programming for Finding the Longest Common Substring
// Time Complexity O(mn)
// Space Complexity O(min(m,n))
template <typename T>
seq longest_match_impl(const T* a, int n, const T* b, int m) {
  if (n < m) {
    auto result = longest_match_impl <T> (b, m, a, n);
    std::swap(result.a, result.b);
    return result;
  }
}

