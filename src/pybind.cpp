/**
 * Copyright (c) 2023-present, Zejun Wang.
 * All rights reserved.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <lcs.h>

namespace py = pybind11;

using POS = std::vector<lcs::seq>;

py::array_t<int> tuple_vec_to_numpy(const POS& vec) {
  const py::ssize_t rows = static_cast<py::ssize_t>(vec.size());
  const py::ssize_t cols = 3;
  py::array_t<int> arr(py::array::ShapeContainer{rows, cols});
  int* p = arr.mutable_data();
  for (py::ssize_t i = 0; i < rows; ++i) {
    p[i * 3 + 0] = std::get<0>(vec[i]);
    p[i * 3 + 1] = std::get<1>(vec[i]);
    p[i * 3 + 2] = std::get<2>(vec[i]);
  }
  return arr;
}

PYBIND11_MODULE(fastlcs, m) {
  m.doc() = "An effective tool for solving LCS problems.";

  m.def("lcs_len", &lcs::lcs_len<wchar_t>);
  m.def("lcs_len_map", &lcs::lcs_len_map<wchar_t>);
  m.def(
    "lcs_dp",
    [](const wchar_t* a, lcs::code_t n, const wchar_t* b, lcs::code_t m) {
      POS result = lcs::lcs_dp<wchar_t>(a, n, b, m);
      return tuple_vec_to_numpy(result);
    }
  );
  m.def(
    "lcs_hirschberg",
    [](const wchar_t* a, lcs::code_t n, const wchar_t* b, lcs::code_t m) {
      POS result = lcs::lcs_hirschberg<wchar_t>(a, n, b, m);
      return tuple_vec_to_numpy(result);
    }  
  );
  m.def(
    "lcs_myers",
    [](const wchar_t* a, lcs::code_t n, const wchar_t* b, lcs::code_t m) {
      POS result = lcs::lcs_myers<wchar_t>(a, n, b, m);
      return tuple_vec_to_numpy(result);
    }
  );
  m.def(
    "longest_match",
    [](const wchar_t* a, lcs::code_t n, const wchar_t* b, lcs::code_t m) {
      auto result = lcs::find_longest_match<wchar_t>(a, n, b, m);
      py::array_t<int> arr(3);
      int* p = arr.mutable_data();
      p[0] = std::get<0>(result);
      p[1] = std::get<1>(result);
      p[2] = std::get<2>(result);
      return arr;
    }
  ); 
  m.def(
    "longest_match_diag",
    [](const wchar_t* a, lcs::code_t n, const wchar_t* b, lcs::code_t m) {
      auto result = lcs::find_longest_match_diag<wchar_t>(a, n, b, m);
      py::array_t<int> arr(3);
      int* p = arr.mutable_data();
      p[0] = std::get<0>(result);
      p[1] = std::get<1>(result);
      p[2] = std::get<2>(result);
      return arr;
    }
  ); 
  m.def("edit_distance", &lcs::edit_distance<wchar_t>);
  m.def("edit_distance_k", &lcs::edit_distance_k<wchar_t>);
}

