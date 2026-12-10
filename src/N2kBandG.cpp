/*
 * N2kBandG.cpp
 *
 * Copyright (c) 2026 Luis Soltero,
 *                    Timo Lappalainen, Kave Oy, www.kave.fi,
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <math.h>
#include "N2kTypes.h"
#include "N2kBandG.h"

// 11 bit manufacturer code, 2 reserved bits (all 1s), 3 bit industry code (4 = marine)
#define BandGCode ((uint16_t)((4 << 13) | (0x3 << 11) | (N2kBandGManufacturerCode & 0x7ff)))  // 0x997d

#define BandGAnglePrecision 0.0001  // rad
#define BandGSpeedPrecision 0.01    // m/s
#define BandGRatioPrecision 0.001   // 1.0 == 100%

static const double BandGTwoPi = 6.283185307179586;  // M_PI is not in strict -std=c++11

static bool AppendKey(tN2kMsg &N2kMsg, uint16_t Key, uint8_t Length)
{
  if ( Key > 0xfff || (Length != 2 && Length != 4) ) return false;
  if ( N2kMsg.GetAvailableDataLength() < 2 + Length ) return false;
  N2kMsg.Add2ByteUInt((uint16_t)((Length << 12) | Key));
  return true;
}

//*****************************************************************************
void SetN2kBandGPGN130824(tN2kMsg &N2kMsg, unsigned char Priority)
{
  N2kMsg.SetPGN(N2kBandGKeyValuePGN);
  N2kMsg.Priority = Priority;
  N2kMsg.Add2ByteUInt(BandGCode);
}

//*****************************************************************************
bool AppendN2kBandGRaw(tN2kMsg &N2kMsg, uint16_t Key, uint8_t Length, uint32_t Value)
{
  if ( !AppendKey(N2kMsg, Key, Length) ) return false;
  if ( Length == 2 ) N2kMsg.Add2ByteUInt((uint16_t)Value);
  else               N2kMsg.Add4ByteUInt(Value);
  return true;
}

//*****************************************************************************
bool AppendN2kBandGAngle(tN2kMsg &N2kMsg, tN2kBandGKey Key, double Radians)
{
  if ( !AppendKey(N2kMsg, Key, 2) ) return false;
  if ( !N2kIsNA(Radians) ) {
    Radians = fmod(Radians, BandGTwoPi);
    if ( Radians < 0 ) Radians += BandGTwoPi;
    // 2pi - half a step rounds to 2pi; send 0 instead
    if ( round(Radians / BandGAnglePrecision) >= round(BandGTwoPi / BandGAnglePrecision) ) Radians = 0;
  }
  N2kMsg.Add2ByteUDouble(Radians, BandGAnglePrecision);
  return true;
}

//*****************************************************************************
bool AppendN2kBandGSpeed(tN2kMsg &N2kMsg, tN2kBandGKey Key, double MetersPerSecond)
{
  if ( !AppendKey(N2kMsg, Key, 2) ) return false;
  if ( Key == N2kBandG_TargetBoatSpeed ) {
    N2kMsg.Add2ByteDouble(MetersPerSecond, BandGSpeedPrecision);    // SPEED_FIX16_CM
  } else {
    N2kMsg.Add2ByteUDouble(MetersPerSecond, BandGSpeedPrecision);   // SPEED_UFIX16_CM
  }
  return true;
}

//*****************************************************************************
bool AppendN2kBandGRatio(tN2kMsg &N2kMsg, tN2kBandGKey Key, double Ratio)
{
  if ( !AppendKey(N2kMsg, Key, 2) ) return false;
  N2kMsg.Add2ByteDouble(Ratio, BandGRatioPrecision);                // PERCENTAGE_FIX16_D
  return true;
}

//*****************************************************************************
void SetN2kBandGPerformance(tN2kMsg &N2kMsg, const tN2kBandGPerformance &Perf, unsigned char Priority)
{
  SetN2kBandGPGN130824(N2kMsg, Priority);
  AppendN2kBandGAngle(N2kMsg, N2kBandG_TargetTWA,                 Perf.TargetTWA);
  AppendN2kBandGSpeed(N2kMsg, N2kBandG_TargetBoatSpeed,           Perf.TargetBoatSpeed);
  AppendN2kBandGSpeed(N2kMsg, N2kBandG_PolarSpeed,                Perf.PolarSpeed);
  AppendN2kBandGRatio(N2kMsg, N2kBandG_PolarPerformance,          Perf.PolarPerformance);
  AppendN2kBandGSpeed(N2kMsg, N2kBandG_VMGToWind,                 Perf.VMGToWind);
  AppendN2kBandGRatio(N2kMsg, N2kBandG_VMGPerformance,            Perf.VMGPerformance);
  AppendN2kBandGAngle(N2kMsg, N2kBandG_OppositeTackTargetHeading, Perf.OppositeTackTargetHeading);
}

//*****************************************************************************
bool ParseN2kBandGPGN130824Item(const tN2kMsg &N2kMsg, int &Index, uint16_t &Key, uint8_t &Length, uint32_t &Value)
{
  if ( N2kMsg.PGN != N2kBandGKeyValuePGN ) return false;
  if ( Index < 2 ) {
    Index = 0;
    if ( (N2kMsg.Get2ByteUInt(Index) & 0x7ff) != N2kBandGManufacturerCode ) return false;
  }
  if ( Index + 2 > N2kMsg.DataLen ) return false;
  uint16_t w = N2kMsg.Get2ByteUInt(Index);
  Key = w & 0xfff;
  Length = (uint8_t)(w >> 12);
  if ( Length == 0 || Index + Length > N2kMsg.DataLen ) return false;
  switch ( Length ) {
  case 1: Value = N2kMsg.GetByte(Index); break;
  case 2: Value = N2kMsg.Get2ByteUInt(Index); break;
  case 4: Value = N2kMsg.Get4ByteUInt(Index); break;
  default:  // unknown size: skip it, keep walking
    Value = 0xffffffff;
    Index += Length;
    break;
  }
  return true;
}

// N2K reserves the top three values of a field: 0x..fd reserved, 0x..fe out of range, 0x..ff not available
static double ToUDouble(uint32_t v, double precision)
{
  return v >= 0xfffd ? N2kDoubleNA : v * precision;
}

static double ToDouble(uint32_t v, double precision)
{
  int16_t s = (int16_t)(uint16_t)v;
  return s >= 0x7ffd ? N2kDoubleNA : s * precision;
}

//*****************************************************************************
bool ParseN2kBandGPerformance(const tN2kMsg &N2kMsg, tN2kBandGPerformance &Perf)
{
  int Index = -1;
  uint16_t Key;
  uint8_t Length;
  uint32_t Value;
  bool found = false;

  while ( ParseN2kBandGPGN130824Item(N2kMsg, Index, Key, Length, Value) ) {
    if ( Length != 2 ) continue;
    switch ( Key ) {
    case N2kBandG_TargetTWA:                 Perf.TargetTWA = ToUDouble(Value, BandGAnglePrecision); break;
    case N2kBandG_TargetBoatSpeed:           Perf.TargetBoatSpeed = ToDouble(Value, BandGSpeedPrecision); break;
    case N2kBandG_PolarSpeed:                Perf.PolarSpeed = ToUDouble(Value, BandGSpeedPrecision); break;
    case N2kBandG_PolarPerformance:          Perf.PolarPerformance = ToDouble(Value, BandGRatioPrecision); break;
    case N2kBandG_VMGToWind:                 Perf.VMGToWind = ToUDouble(Value, BandGSpeedPrecision); break;
    case N2kBandG_VMGPerformance:            Perf.VMGPerformance = ToDouble(Value, BandGRatioPrecision); break;
    case N2kBandG_OppositeTackTargetHeading: Perf.OppositeTackTargetHeading = ToUDouble(Value, BandGAnglePrecision); break;
    default: continue;
    }
    found = true;
  }
  return found;
}
