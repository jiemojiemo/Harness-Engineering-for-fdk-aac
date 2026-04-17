#include <gtest/gtest.h>

#include "../../libDRCdec/src/drcGainDec_preprocess.cpp"

namespace {

CUSTOM_DRC_CHAR_SIGMOID MakeIdentitySigmoid() {
  return {FL2FXCONST_SGL(1.0f / (float)(1 << 6)),
          FL2FXCONST_SGL(1.0f / (float)(1 << 2)), MAXVAL_SGL, 0};
}

CUSTOM_DRC_CHAR_NODES MakeAscendingNodes() {
  return {2,
          {DRC_INPUT_LOUDNESS_TARGET_SGL,
           FL2FXCONST_SGL(-27.0f / (float)(1 << 7)),
           FL2FXCONST_SGL(-23.0f / (float)(1 << 7))},
          {FL2FXCONST_SGL(0.0f / (float)(1 << 7)),
           FL2FXCONST_SGL(1.0f / (float)(1 << 7)),
           FL2FXCONST_SGL(2.0f / (float)(1 << 7))}};
}

CUSTOM_DRC_CHAR_NODES MakeDescendingNodes() {
  return {2,
          {DRC_INPUT_LOUDNESS_TARGET_SGL,
           FL2FXCONST_SGL(-35.0f / (float)(1 << 7)),
           FL2FXCONST_SGL(-39.0f / (float)(1 << 7))},
          {FL2FXCONST_SGL(0.0f / (float)(1 << 7)),
           FL2FXCONST_SGL(1.0f / (float)(1 << 7)),
           FL2FXCONST_SGL(2.0f / (float)(1 << 7))}};
}

CUSTOM_DRC_CHAR_NODES MakeInconsistentNodes() {
  return {2,
          {FL2FXCONST_SGL(-40.0f / (float)(1 << 7)),
           FL2FXCONST_SGL(-32.0f / (float)(1 << 7)),
           FL2FXCONST_SGL(-24.0f / (float)(1 << 7))},
          {FL2FXCONST_SGL(0.0f / (float)(1 << 7)),
           FL2FXCONST_SGL(1.0f / (float)(1 << 7)),
           FL2FXCONST_SGL(0.0f / (float)(1 << 7))}};
}

}  // namespace

TEST(DrcGainDecPreprocessTest, GetCicpCharacteristicReturnsExpectedTables) {
  CHARACTERISTIC_FORMAT formats[2] = {};
  const CUSTOM_DRC_CHAR* chars[2] = {};

  EXPECT_EQ(_getCicpCharacteristic(1, formats, chars), DE_OK);
  EXPECT_EQ(formats[CS_LEFT], CF_SIGMOID);
  EXPECT_EQ(formats[CS_RIGHT], CF_SIGMOID);
  EXPECT_EQ(chars[CS_LEFT],
            reinterpret_cast<const CUSTOM_DRC_CHAR*>(&cicpDrcCharSigmoidLeft[0]));
  EXPECT_EQ(chars[CS_RIGHT],
            reinterpret_cast<const CUSTOM_DRC_CHAR*>(&cicpDrcCharSigmoidRight[0]));

  EXPECT_EQ(_getCicpCharacteristic(7, formats, chars), DE_OK);
  EXPECT_EQ(formats[CS_LEFT], CF_NODES);
  EXPECT_EQ(formats[CS_RIGHT], CF_NODES);
  EXPECT_EQ(chars[CS_LEFT],
            reinterpret_cast<const CUSTOM_DRC_CHAR*>(&cicpDrcCharNodesLeft[0]));
  EXPECT_EQ(chars[CS_RIGHT],
            reinterpret_cast<const CUSTOM_DRC_CHAR*>(&cicpDrcCharNodesRight[0]));
}

TEST(DrcGainDecPreprocessTest, GetCicpCharacteristicRejectsOutOfRangeIndex) {
  CHARACTERISTIC_FORMAT formats[2] = {};
  const CUSTOM_DRC_CHAR* chars[2] = {};

  EXPECT_EQ(_getCicpCharacteristic(0, formats, chars), DE_NOT_OK);
  EXPECT_EQ(_getCicpCharacteristic(12, formats, chars), DE_NOT_OK);
}

TEST(DrcGainDecPreprocessTest, GetSignReturnsPolarity) {
  EXPECT_EQ(_getSign(FL2FXCONST_SGL(1.0f / (float)(1 << 7))), 1);
  EXPECT_EQ(_getSign(static_cast<FIXP_SGL>(0)), 0);
  EXPECT_EQ(_getSign(FL2FXCONST_SGL(-1.0f / (float)(1 << 7))), -1);
}

TEST(DrcGainDecPreprocessTest, GetSlopeSignHandlesSigmoidAndNodeShapes) {
  int slopeSign = 0;

  const CUSTOM_DRC_CHAR_SIGMOID identity = MakeIdentitySigmoid();
  EXPECT_EQ(_getSlopeSign(CF_SIGMOID,
                          reinterpret_cast<const CUSTOM_DRC_CHAR*>(&identity),
                          &slopeSign),
            DE_OK);
  EXPECT_EQ(slopeSign, -1);

  CUSTOM_DRC_CHAR_SIGMOID flipped = MakeIdentitySigmoid();
  flipped.flipSign = 1;
  EXPECT_EQ(_getSlopeSign(CF_SIGMOID,
                          reinterpret_cast<const CUSTOM_DRC_CHAR*>(&flipped),
                          &slopeSign),
            DE_OK);
  EXPECT_EQ(slopeSign, 1);

  CUSTOM_DRC_CHAR_NODES nodes = MakeAscendingNodes();
  EXPECT_EQ(_getSlopeSign(CF_NODES, reinterpret_cast<const CUSTOM_DRC_CHAR*>(&nodes),
                          &slopeSign),
            DE_OK);
  EXPECT_EQ(slopeSign, 1);

  CUSTOM_DRC_CHAR_NODES inconsistent = MakeInconsistentNodes();
  EXPECT_EQ(_getSlopeSign(CF_NODES,
                          reinterpret_cast<const CUSTOM_DRC_CHAR*>(&inconsistent),
                          &slopeSign),
            DE_NOT_OK);
}

TEST(DrcGainDecPreprocessTest, IsSlopeNegativeDetectsMatchingAndMismatchedSides) {
  const CUSTOM_DRC_CHAR* chars[2] = {};
  CHARACTERISTIC_FORMAT formats[2] = {};
  int slopeIsNegative = 0;

  CUSTOM_DRC_CHAR_SIGMOID left = MakeIdentitySigmoid();
  left.flipSign = 0;
  CUSTOM_DRC_CHAR_SIGMOID right = MakeIdentitySigmoid();
  right.flipSign = 0;
  formats[CS_LEFT] = CF_SIGMOID;
  formats[CS_RIGHT] = CF_SIGMOID;
  chars[CS_LEFT] = reinterpret_cast<const CUSTOM_DRC_CHAR*>(&left);
  chars[CS_RIGHT] = reinterpret_cast<const CUSTOM_DRC_CHAR*>(&right);

  EXPECT_EQ(_isSlopeNegative(formats, chars, &slopeIsNegative), DE_OK);
  EXPECT_EQ(slopeIsNegative, 1);

  right.flipSign = 1;
  EXPECT_EQ(_isSlopeNegative(formats, chars, &slopeIsNegative), DE_NOT_OK);
}

TEST(DrcGainDecPreprocessTest, CompressorIONodesCoversInterpolationAndFallback) {
  FIXP_DBL out = 0;

  CUSTOM_DRC_CHAR_NODES descending = MakeDescendingNodes();
  EXPECT_EQ(_compressorIO_nodes(&descending,
                                DRC_INPUT_LOUDNESS_TARGET -
                                    FL2FXCONST_DBL(2.0f / (float)(1 << 7)),
                                &out),
            DE_OK);
  EXPECT_GT(out, FX_SGL2FX_DBL(descending.nodeGain[0]));
  EXPECT_LT(out, FX_SGL2FX_DBL(descending.nodeGain[1]));

  EXPECT_EQ(_compressorIO_nodes(&descending,
                                DRC_INPUT_LOUDNESS_TARGET -
                                    FL2FXCONST_DBL(32.0f / (float)(1 << 7)),
                                &out),
            DE_OK);
  EXPECT_EQ(out,
            FX_SGL2FX_DBL(descending.nodeGain[descending.characteristicNodeCount]));

  CUSTOM_DRC_CHAR_NODES ascending = MakeAscendingNodes();
  EXPECT_EQ(_compressorIO_nodes(&ascending,
                                DRC_INPUT_LOUDNESS_TARGET +
                                    FL2FXCONST_DBL(2.0f / (float)(1 << 7)),
                                &out),
            DE_OK);
  EXPECT_GT(out, FX_SGL2FX_DBL(ascending.nodeGain[0]));
  EXPECT_LT(out, FX_SGL2FX_DBL(ascending.nodeGain[1]));

  EXPECT_EQ(_compressorIO_nodes(&ascending,
                                DRC_INPUT_LOUDNESS_TARGET +
                                    FL2FXCONST_DBL(32.0f / (float)(1 << 7)),
                                &out),
            DE_OK);
  EXPECT_EQ(out,
            FX_SGL2FX_DBL(ascending.nodeGain[ascending.characteristicNodeCount]));
}

TEST(DrcGainDecPreprocessTest, CompressorIONodesInverseCoversPositiveAndNegativePaths) {
  FIXP_DBL inLev = 0;

  CUSTOM_DRC_CHAR_NODES ascending = MakeAscendingNodes();
  EXPECT_EQ(_compressorIO_nodes_inverse(&ascending, static_cast<FIXP_SGL>(0),
                                        &inLev),
            DE_OK);
  EXPECT_EQ(inLev, DRC_INPUT_LOUDNESS_TARGET);

  EXPECT_EQ(_compressorIO_nodes_inverse(
                &ascending, ascending.nodeGain[ascending.characteristicNodeCount] +
                               FL2FXCONST_SGL(1.0f / (float)(1 << 7)),
                &inLev),
            DE_OK);
  EXPECT_EQ(inLev, FX_SGL2FX_DBL(ascending.nodeLevel[ascending.characteristicNodeCount]));

  EXPECT_EQ(_compressorIO_nodes_inverse(&ascending, ascending.nodeGain[1],
                                        &inLev),
            DE_OK);
  EXPECT_EQ(inLev, FX_SGL2FX_DBL(ascending.nodeLevel[1]));

  CUSTOM_DRC_CHAR_NODES descending = {2,
                                      {DRC_INPUT_LOUDNESS_TARGET_SGL,
                                       FL2FXCONST_SGL(-35.0f / (float)(1 << 7)),
                                       FL2FXCONST_SGL(-39.0f / (float)(1 << 7))},
                                      {FL2FXCONST_SGL(0.0f / (float)(1 << 7)),
                                       FL2FXCONST_SGL(-1.0f / (float)(1 << 7)),
                                       FL2FXCONST_SGL(-2.0f / (float)(1 << 7))}};

  EXPECT_EQ(_compressorIO_nodes_inverse(&descending, static_cast<FIXP_SGL>(0),
                                        &inLev),
            DE_OK);
  EXPECT_EQ(inLev, DRC_INPUT_LOUDNESS_TARGET);

  EXPECT_EQ(_compressorIO_nodes_inverse(
                &descending, descending.nodeGain[descending.characteristicNodeCount] -
                                 FL2FXCONST_SGL(1.0f / (float)(1 << 7)),
                &inLev),
            DE_OK);
  EXPECT_EQ(inLev,
            FX_SGL2FX_DBL(descending.nodeLevel[descending.characteristicNodeCount]));

  EXPECT_EQ(_compressorIO_nodes_inverse(&descending, descending.nodeGain[1],
                                        &inLev),
            DE_OK);
  EXPECT_EQ(inLev, FX_SGL2FX_DBL(descending.nodeLevel[1]));
}

TEST(DrcGainDecPreprocessTest, MapGainSupportsSigmoidAndNodesAndRejectsInvalidSource) {
  FIXP_DBL out = 123;
  const CUSTOM_DRC_CHAR_SIGMOID sigmoid = MakeIdentitySigmoid();
  const CUSTOM_DRC_CHAR_NODES nodes = MakeAscendingNodes();

  EXPECT_EQ(_mapGain(CF_SIGMOID, reinterpret_cast<const CUSTOM_DRC_CHAR*>(&sigmoid),
                     CF_SIGMOID, reinterpret_cast<const CUSTOM_DRC_CHAR*>(&sigmoid),
                     static_cast<FIXP_SGL>(0), &out),
            DE_OK);
  EXPECT_EQ(out, static_cast<FIXP_DBL>(0));

  EXPECT_EQ(_mapGain(CF_NODES, reinterpret_cast<const CUSTOM_DRC_CHAR*>(&nodes),
                     CF_NODES, reinterpret_cast<const CUSTOM_DRC_CHAR*>(&nodes),
                     static_cast<FIXP_SGL>(0), &out),
            DE_OK);
  EXPECT_EQ(out, static_cast<FIXP_DBL>(0));

  out = 321;
  EXPECT_EQ(_mapGain(CF_SIGMOID, reinterpret_cast<const CUSTOM_DRC_CHAR*>(&sigmoid),
                     static_cast<CHARACTERISTIC_FORMAT>(99), nullptr,
                     static_cast<FIXP_SGL>(0), &out),
            DE_OK);
  EXPECT_EQ(out, static_cast<FIXP_DBL>(321));

  EXPECT_EQ(_mapGain(static_cast<CHARACTERISTIC_FORMAT>(99), nullptr, CF_SIGMOID,
                     reinterpret_cast<const CUSTOM_DRC_CHAR*>(&sigmoid),
                     static_cast<FIXP_SGL>(0), &out),
            DE_NOT_OK);
}
