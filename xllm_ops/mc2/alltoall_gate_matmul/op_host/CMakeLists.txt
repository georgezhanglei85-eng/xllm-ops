# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms of the
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
# See the License for the specific language governing permissions and limitations under the License.
# -----------------------------------------------------------------------------------------------------------

# AlltoallGateMatmul (upstream name AlltoAllMatmul): migrated verbatim from ops-transformer (gitcode cann/ops-transformer,
# commit e4f2ce302d030eb7b049d6937cca914901e5e039). op_host / op_api and every file under
# op_kernel/arch22 (now op_kernel/a3) are unmodified; two additions adapt to xllm-ops:
# op_kernel/alltoall_gate_matmul.cpp (a forwarding shim to a3, the entry upstream selects for
# every SoC other than ascend950/960; the A5 sources themselves are not vendored) and this build script.
#
# Upstream equivalent (mc2/alltoall_gate_matmul/op_host/CMakeLists.txt) used:
#   add_modules_sources_with_soc(OP_API_INDEPENDENT ON OP_MC2_ENABLE ON
#       OPTYPE allto_all_matmul allto_all_matmul ACLNNTYPE aclnn aclnn_inner)  [upstream op name]
#   set(allto_all_matmul_depends mc2/common mc2/3rd mc2/matmul_allto_all)
# xllm-ops has no add_modules_sources_with_soc / mc2 dependency propagation, so the aclnn and
# aclnn_inner interfaces plus the shared MC2 host tiling sources are wired up explicitly below.

add_op_to_compiled_list()

add_ops_compile_options(
    OP_NAME AlltoallGateMatmul
    OPTIONS --cce-auto-sync=off
            -Wno-deprecated-declarations
            # mc2/common/op_kernel/apace/utils/op_state_dump.h calls a function template with
            # explicit template arguments before its declaration (legal since C++20); with
            # -std=c++17 clang reports "-Wc++20-extensions", which -Werror would turn into an error.
            -Wno-c++20-extensions
            -Werror
            -DASCENDC_DUMP=0
)

# Same as upstream (mc2/alltoall_gate_matmul/op_host/CMakeLists.txt): on A3 the kernel is built with
# AI Core exception auto-restart. The arch22 tiling key only uses MIX_AIC_1_2 selectors
# (KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2) in a3/alltoall_gate_matmul.cpp), which CANN
# 9.0.0's tikcpp accepts under this flag.
string(TOLOWER "${SOC_VERSION}" _A2AMM_SOC_LOWER)
string(TOLOWER "${ASCEND_COMPUTE_UNIT}" _A2AMM_UNIT_LOWER)
if(_A2AMM_SOC_LOWER MATCHES "ascend910_93" OR _A2AMM_UNIT_LOWER MATCHES "ascend910_93")
    add_ops_compile_options(
        OP_NAME AlltoallGateMatmul
        OPTIONS -DAICORE_EXCEPTION_RESTART
    )
endif()

# Debug switches for the gate transpose stage (see mc2_vec_transpose_gate.h). Unset -> the header's defaults
# (both optimizations on). Set e.g. A2AMM_GATE_KERNEL_DEFS="-DGATE_OPT_FAST_MUL=0" to disable one of them.
if(DEFINED ENV{A2AMM_GATE_KERNEL_DEFS} AND NOT "$ENV{A2AMM_GATE_KERNEL_DEFS}" STREQUAL "")
    separate_arguments(_A2AMM_GATE_DEFS UNIX_COMMAND "$ENV{A2AMM_GATE_KERNEL_DEFS}")
    add_ops_compile_options(
        OP_NAME AlltoallGateMatmul
        OPTIONS ${_A2AMM_GATE_DEFS}
    )
    message(STATUS "AlltoallGateMatmul: gate debug defines = ${_A2AMM_GATE_DEFS}")
endif()

if (BUILD_OPEN_PROJECT)
    target_sources(op_host_aclnnInner PRIVATE
        alltoall_gate_matmul_def.cpp
    )
    # alltoall_gate_matmul_def.cpp includes ops-transformer's common/include/op_host/op_const_def_transformer.h
    # (vendored verbatim under <repo>/common/include/op_host). The ops project is configured with
    # xllm_ops/ as CMAKE_SOURCE_DIR, so the repo root (which owns common/include) is one level up.
    target_include_directories(op_host_aclnnInner PRIVATE
        ${CMAKE_SOURCE_DIR}/..
    )
endif()

if (NOT BUILD_OPS_RTY_KERNEL)
    set(_MC2_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../)

    # ---- shared MC2 host sources (upstream: mc2/common/CMakeLists.txt + mc2/3rd/CMakeLists.txt) ----
    # NOTE on the "*_arch35.cpp" sources below: despite the name they are host-side tiling code shared by
    # every SoC. The generic tiling registration of the 3rd-party matmul libraries calls into them, e.g.
    # 3rd/batch_mat_mul_v3/op_host/op_tiling/batch_mat_mul_v3_tiling.cpp instantiates
    # Mc2batch_matmul_v3_advanced::Mc2BatchMatMulV3Tiling, whose only definition lives in
    # 3rd/batch_mat_mul_v3/op_host/op_tiling/arch35/. Leaving them out builds fine but the tiling library
    # then has undefined symbols and cannot be dlopen'ed at run time ("The tiling function does not exist").
    set(_MC2_COMMON_TILING_SRCS
        ${_MC2_ROOT}/common/utils/context_transfer.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/hccl_formulaic_tiling.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/hccl_performance.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/hccl_performance_arch35.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/matmul_formulaic_tiling.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/matmul_performance.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/mc2_matmul_aiv_mode_common.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/mc2_fit_based_balance_tiling.cpp
        ${_MC2_ROOT}/common/utils/mc2_hcom_topo_info.cpp
        ${_MC2_ROOT}/common/utils/mc2_comm_algo_selector.cpp
        ${_MC2_ROOT}/common/utils/mc2_log.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/mc2_matmul_tiling_cfg.cpp
        ${_MC2_ROOT}/common/utils/mc2_moe_utils.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/mc2_tiling_utils.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/moe_ep_window_layout.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/moe_tiling_base.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/one_calc_two_comm_tiling.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/new_mc2_matmul_tiling_cfg.cpp
        ${_MC2_ROOT}/common/op_host/op_tiling/new_mc2_tiling_utils.cpp
    )
    file(GLOB _MC2_3RD_TILING_SRCS
        ${_MC2_ROOT}/3rd/mat_mul_v3/op_host/op_tiling/*.cpp
        ${_MC2_ROOT}/3rd/mat_mul_v3/op_host/op_tiling/arch35/*.cpp
        ${_MC2_ROOT}/3rd/batch_mat_mul_v3/op_host/op_tiling/*.cpp
        ${_MC2_ROOT}/3rd/batch_mat_mul_v3/op_host/op_tiling/arch35/*.cpp
        ${_MC2_ROOT}/3rd/quant_batch_matmul_v3/op_host/op_tiling/*.cpp
        ${_MC2_ROOT}/3rd/quant_batch_matmul_v3/op_host/op_tiling/arch35/*.cpp
        ${_MC2_ROOT}/3rd/weight_quant_batch_matmul_v2/op_host/op_tiling/*.cpp
        ${_MC2_ROOT}/3rd/weight_quant_batch_matmul_v2/op_host/op_tiling/arch35/*.cpp
        ${_MC2_ROOT}/3rd/common/op_host/op_tiling/*.cpp
        ${_MC2_ROOT}/3rd/grouped_matmul/op_tiling/*.cpp
    )
    file(GLOB _MC2_A2A_COMMON_SRCS
        ${_MC2_ROOT}/matmul_allto_all/op_host/op_tiling/common/*.cpp
    )

    add_modules_sources(
        OPTYPE alltoall_gate_matmul
        ACLNNTYPE aclnn_inner
        OP_API_INDEPENDENT ON
        OP_API_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../op_api)

    # ---- op_api: shared MC2 aclnn helpers used by alltoall_gate_matmul_base.cpp ----
    # mc2_aclnn_util.cpp (verbatim upstream) calls Ops::Transformer::IsTransposeLastTwoDims(aclTensor const*),
    # whose only definition lives in 3rd/common/op_host/op_api/mc2_3rd_matmul_util.cpp. That file cannot be
    # compiled here: it includes repository-internal CANN development headers (op_api/op_api_def.h, level0/*.h)
    # that are not shipped with the CANN toolkit. op_api/is_transpose_last_two_dims.cpp supplies the definition
    # with the function body copied verbatim from upstream. Without it libcust_opapi.so keeps an undefined
    # symbol, dlopen() of the whole library fails and torch_npu silently falls back to the CANN built-in
    # aclnn entry (13 attributes, without comm_mode) while tiling comes from this package
    # -> "index 13 out of range 13" / "comm_mode ... should be ai_cpu".
    set(_MC2_COMMON_OPAPI_SRCS
        ${CMAKE_CURRENT_SOURCE_DIR}/op_api/is_transpose_last_two_dims.cpp
        ${_MC2_ROOT}/common/op_api/mc2_aclnn_util.cpp
        ${_MC2_ROOT}/common/op_api/mc2_context.cpp
        ${_MC2_ROOT}/matmul_allto_all/op_api/matmul_allto_all_util.cpp
    )
    target_sources(${OPHOST_NAME}_opapi_obj PRIVATE ${_MC2_COMMON_OPAPI_SRCS})
    # Upstream ops-transformer (cmake/obj_func.cmake) compiles every opapi object with
    # OP_LOG_LIBOPAPI_ONLY so that mc2_log_compat.h routes OP_LOGE_LIBOPAPI_REPORT to opdev's
    # DOplogSub; xllm-ops' add_modules_sources does not set it, and without it the host branch
    # expands D_OP_LOGE with opdev's (errCode-first) signature -> "expected ')' before ...".
    target_compile_options(${OPHOST_NAME}_opapi_obj PRIVATE -DOP_LOG_LIBOPAPI_ONLY)
    target_include_directories(${OPHOST_NAME}_opapi_obj PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../op_api
        ${_MC2_ROOT}
        ${_MC2_ROOT}/common
        ${_MC2_ROOT}/common/utils
        ${_MC2_ROOT}/common/op_host/op_api
        ${_MC2_ROOT}/common/op_kernel
        ${_MC2_ROOT}/3rd
        ${_MC2_ROOT}/3rd/ops_legacy/op_api
        ${_MC2_ROOT}/matmul_allto_all/op_api
        ${CMAKE_SOURCE_DIR}/..
        # op_api/*_base.cpp includes the opbuild-generated aclnnInner_<op>.h
        ${ASCEND_AUTOGEN_DIR}/inner
    )

    target_sources(${OPHOST_NAME}_tiling_obj PRIVATE
        ${_MC2_COMMON_TILING_SRCS}
        ${_MC2_3RD_TILING_SRCS}
        ${_MC2_A2A_COMMON_SRCS}
        ${_MC2_ROOT}/common/op_host/mc2_common_infershape.cpp
    )

    target_include_directories(${OPHOST_NAME}_tiling_obj PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/op_tiling
        ${CMAKE_CURRENT_SOURCE_DIR}/../op_kernel
        ${_MC2_ROOT}
        ${_MC2_ROOT}/common
        ${_MC2_ROOT}/common/utils
        ${_MC2_ROOT}/common/op_host
        ${_MC2_ROOT}/common/op_host/op_tiling
        ${_MC2_ROOT}/common/op_kernel
        ${_MC2_ROOT}/3rd
        # matmul_allto_all_util_tiling.h includes "common/include/op_host/op_const_def_transformer.h"
        # relative to the repository root (xllm_ops/..), exactly as in upstream ops-transformer.
        ${CMAKE_SOURCE_DIR}/..
    )
    target_include_directories(${OPHOST_NAME}_infer_obj PRIVATE ${_MC2_ROOT}/common/utils)

    # ---- kernel-side dependency directories ----
    # The upstream kernel sources reach their shared code through relative includes such as
    # `../../common/op_kernel/...` and `../../../3rd/...` (relative to mc2/alltoall_gate_matmul/op_kernel/,
    # i.e. resolving to mc2/common and mc2/3rd). xllm-ops copies an operator directory to
    # <binary>/<unit>/src/<op>/ before invoking opc, so the same relative paths only work if
    # mc2/common, mc2/3rd and mc2/matmul_allto_all are present next to it under src/.
    # The <op>_<unit>_src_copy targets belong to the top-level makefile project, while this
    # operator directory is configured inside the prepare_build sub-project, so they cannot be
    # reached from here. Staging is therefore done at configure time (build.sh configures a fresh
    # build directory for every kernel build, and any re-configure refreshes the copies).
    set(_A2AMM_MC2_DEP_DIRS common 3rd matmul_allto_all)
    foreach(_unit ${ASCEND_COMPUTE_UNIT})
        set(_src_root ${ASCEND_BINARY_OUT_DIR}/${_unit}/src)
        foreach(_dep ${_A2AMM_MC2_DEP_DIRS})
            # file(COPY) is timestamp-based, so re-running configure only refreshes changed files.
            file(COPY "${_MC2_ROOT}/${_dep}" DESTINATION "${_src_root}")
        endforeach()

        # The A3 kernel (op_kernel/a3, upstream arch22) reaches all
        # of its shared headers through the relative includes above and through CANN's own
        # headers (basic_api/, lib/, kernel_tiling/, utils/std/); it needs nothing from the
        # shared `ascendc/common` directory that upstream ops-transformer fills, so none is staged.
    endforeach()
endif()
