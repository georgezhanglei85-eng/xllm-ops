/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 *
 * xllm-ops kernel entry shim for AlltoallGateMatmul.
 *
 * xllm-ops' AscendC build (cmake/scripts/util/ascendc_impl_build.py :: get_kernel_source) always
 * compiles the kernel from `<op_dir>/op_kernel/<op_name>.cpp`. The upstream ops-transformer
 * operator keeps its kernel entries in per-architecture sub-directories and selects one by SoC
 * (cmake/scripts/util/ascendc_impl_build.py :: _get_src): arch35 is only taken for
 * ascend950 / ascend960dt / ascend960pr, every other SoC - including Ascend 910_93 (A3) - uses
 * arch22. This file therefore forwards to arch22; every line of kernel code still lives in the
 * unmodified upstream sources under arch22/ and mc2/common/.
 */
#include "a3/alltoall_gate_matmul.cpp"
