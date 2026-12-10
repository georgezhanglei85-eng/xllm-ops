/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*!
 * \file alltoall_gate_matmul_tiling_910b.h
 * \brief
 */

#ifndef ALLTOALL_GATE_MATMUL_TILING_910B_H
#define ALLTOALL_GATE_MATMUL_TILING_910B_H

#include "../../../op_kernel/a3/alltoall_gate_matmul_tiling.h"
#include "../../../op_kernel/a3/alltoall_gate_matmul_tiling_key.h"
#include "../alltoall_gate_matmul_tiling_base.h"
#include "mc2/matmul_allto_all/op_host/op_tiling/common/matmul_allto_all_util_tiling.h"
#include "mc2_matmul_tiling_cfg.h"
#include "op_host/op_tiling/new_mc2_tiling_utils.h"
#include "securec.h"

namespace MC2Tiling {
using namespace optiling;

struct AlltoallGateMatmulTilingValue {
    int32_t value = -1;
    std::map<int, std::vector<std::vector<int>>> conditionMap = {};
    explicit AlltoallGateMatmulTilingValue(int32_t v = -1, std::map<int, std::vector<std::vector<int>>> m = {})
        : value(v),
          conditionMap(std::move(m))
    {}
};

class AlltoallGateMatmulTiling910b : public AlltoallGateMatmulTilingBase {
public:
    explicit AlltoallGateMatmulTiling910b(gert::TilingContext* context);
    ~AlltoallGateMatmulTiling910b() override = default;

protected:
    bool IsCapable() override; // 恒为true
    ge::graphStatus DoOpTiling() override;
    ge::graphStatus GetWorkspaceSize() override;
    ge::graphStatus PostTiling() override;
    uint64_t GetTilingKey() const override;

    void CalcQuantWorkspaceSize(const CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    void CalcQuantTokenNumPerUb(const CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    ge::graphStatus CheckOpInputInfo(AlltoallGateMatmulInfo& info);
    ge::graphStatus CheckAndSetAttrsInfo(AlltoallGateMatmulInfo& info);
    ge::graphStatus CheckTensorDataType(AlltoallGateMatmulInfo& info);
    ge::graphStatus CheckQuantScaleDataType(const AlltoallGateMatmulInfo& info, ge::DataType x1Dtype, ge::DataType x2Dtype);
    ge::graphStatus CheckQuantScaleShape(const AlltoallGateMatmulInfo& info, int64_t tokenSize);
    ge::graphStatus CheckQuantMatrixShape(const AlltoallGateMatmulInfo& info, int64_t tokenSize);
    ge::graphStatus CheckX2ScaleShape(const AlltoallGateMatmulInfo& info);
    ge::graphStatus CheckShapeInfo(AlltoallGateMatmulInfo& info);
    ge::graphStatus DoMmCommTiling(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    // basic和A4W4的tiling
    void DoTwoRankTiling(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    void DoFourRankTiling(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    void DoEightRankTiling(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    // A16W8的tiling
    void AlltoallGateMatmulNPU910BTwoRankA16W8Tiling(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    void AlltoallGateMatmulNPU910BFourRankA16W8Tiling(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    void AlltoallGateMatmulNPU910BEightRankA16W8Tiling(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    // A16W4的tiling
    void AlltoallGateMatmulNPU910BTwoRankA16W4Tiling(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    void AlltoallGateMatmulNPU910BFourRankA16W4Tiling(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    void AlltoallGateMatmulNPU910BEightRankA16W4Tiling(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);
    void CalTilingParam(CoCTiling& cocTilingData, const std::map<int*, AlltoallGateMatmulTilingValue>& TilingParamMap,
                        AlltoallGateMatmulInfo& info);
    void DecodeTilingData(int32_t code, CoCTiling& cocTilingData);
    ge::graphStatus SetHcclTiling(AlltoallGateMatmulTilingData* tilingData);
    void PrintAlltoallGateMatmulTilingData(CoCTiling& cocTilingData, AlltoallGateMatmulInfo& info);

private:
    bool x2Transpose = false;
    bool hasBias = false;
    uint32_t quantType = TILINGKEY_TPL_NOQUANT;
    uint32_t biasDtype_ = 0;
    uint32_t rankSize = 0;
    uint32_t orgM = 0;
    uint32_t orgN = 0;
    uint32_t orgK = 0;
    uint32_t numBlocks = 1U;
    size_t quantWorkspaceSize = 0;
};
} // namespace MC2Tiling
#endif
