/**
 * Copyright (c) 2023-present, Zejun Wang.
 * All rights reserved.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <pybind11/stl.h>
#include <lcs.h>

namespace py = pybind11;

using POS = std::vector<lcs::seq>;

PYBIND11_MODULE(fastlcs, m) {
  m.doc() = "An effective tool for solving LCS problems.";

  py::class_<lcs::seq>(m, "seq")
    .def(py::init<>())
    .def_readwrite("a", &lcs::seq::a)
    .def_readwrite("b", &lcs::seq::b)
    .def_readwrite("l", &lcs::seq::l);
 
  PYBIND11_NUMPY_DTYPE(lcs::seq, a, b, l);

  m.def("lcs_len", &lcs::lcs_len<wchar_t>);
  m.def("lcs_len_map", &lcs::lcs_len_map<wchar_t>);
  m.def(
    "lcs_dp",
    [](const wchar_t* a, lcs::code_t n, const wchar_t* b, lcs::code_t m) {
      POS result = lcs::lcs_dp<wchar_t>(a, n, b, m);
      // 移动构造到堆上: 只转移缓冲指针, 无元素拷贝
      auto* vec = new POS(std::move(result));
      // 用 capsule 接管所有权, 数组析构时自动 delete vec
      py::capsule owner(vec, [](void* p) {
        delete static_cast<POS*>(p);
      });
      return py::array_t<lcs::seq>(vec->size(), vec->data(), owner);
    }
  );
  m.def(
    "lcs_hirschberg",
    [](const wchar_t* a, lcs::code_t n, const wchar_t* b, lcs::code_t m) {
      POS result = lcs::lcs_hirschberg<wchar_t>(a, n, b, m);
      // 移动构造到堆上: 只转移缓冲指针, 无元素拷贝
      auto* vec = new POS(std::move(result));
      // 用 capsule 接管所有权, 数组析构时自动 delete vec
      py::capsule owner(vec, [](void* p) {
        delete static_cast<POS*>(p);
      });
      return py::array_t<lcs::seq>(vec->size(), vec->data(), owner);
    }
  );
  m.def(
    "lcs_myers",
    [](const wchar_t* a, lcs::code_t n, const wchar_t* b, lcs::code_t m) {
      POS result = lcs::lcs_myers<wchar_t>(a, n, b, m);
      // 移动构造到堆上: 只转移缓冲指针, 无元素拷贝
      auto* vec = new POS(std::move(result));
      // 用 capsule 接管所有权, 数组析构时自动 delete vec
      py::capsule owner(vec, [](void* p) {
        delete static_cast<POS*>(p);
      });
      return py::array_t<lcs::seq>(vec->size(), vec->data(), owner);
    }
  );
  m.def("longest_match", &lcs::find_longest_match<wchar_t>);
  m.def("longest_match_diag", &lcs::find_longest_match_diag<wchar_t>);
  m.def("edit_distance", &lcs::edit_distance<wchar_t>);
  m.def("edit_distance_k", &lcs::edit_distance_k<wchar_t>);
}

