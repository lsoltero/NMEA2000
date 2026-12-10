/*
 * N2kBandG.h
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

/*
 * B&G (Navico) proprietary PGN 130824 "Key-Value Data".
 *
 * B&G has not published this PGN.  The layout here is community reverse
 * engineered and NOT verified against a B&G display:
 *   - canboat database/pgns/130824-bGKeyValueData.yaml and
 *     database/lookups/BANDG_KEY_VALUE.yaml (master, 2026)
 *   - htool/signalk-bandg-performance-plugin (lib/performance-pgn.js)
 *
 * Fast packet.  Bytes 0-1: manufacturer code 381 (B&G), 2 reserved bits,
 * industry code 4 (marine), i.e. 0x7d 0x99.  Then any number of items:
 *   16 bit LE word: key in the low 12 bits, value length in bytes (2 or 4)
 *                   in the high 4 bits
 *   value, LE, of that length
 */

#ifndef _N2kBandG_H_
#define _N2kBandG_H_

#include "N2kMsg.h"
#include "N2kTypes.h"
#include <stdint.h>

#define N2kBandGManufacturerCode 381
#define N2kBandGKeyValuePGN 130824L

/*************************************************************************//**
 * \enum tN2kBandGKey
 * \brief Keys of PGN 130824 used for sailing performance (canboat names)
 */
enum tN2kBandGKey {
		   N2kBandG_OptimumWindAngle          = 53,   // angle, 0.0001 rad, unsigned
		   N2kBandG_TargetTWA                 = 83,   // angle, 0.0001 rad, unsigned
		   N2kBandG_Course                    = 105,  // angle, 0.0001 rad, unsigned
		   N2kBandG_PolarPerformance          = 124,  // ratio x1000, signed (1.0 == 100%)
		   N2kBandG_TargetBoatSpeed           = 125,  // speed, 0.01 m/s, signed
		   N2kBandG_PolarSpeed                = 126,  // speed, 0.01 m/s, unsigned
		   N2kBandG_VMGToWind                 = 127,  // speed, 0.01 m/s, unsigned
		   N2kBandG_HeadingOnOppositeTack     = 154,  // angle, 0.0001 rad, unsigned
		   N2kBandG_VMGPerformance            = 285,  // ratio x1000, signed
		   N2kBandG_OppositeTackCOG           = 306,  // angle, 0.0001 rad, unsigned
		   N2kBandG_OppositeTackTargetHeading = 307   // angle, 0.0001 rad, unsigned
};

/*************************************************************************//**
 * \brief Sailing performance values carried in PGN 130824.
 *
 * SI units: radians, m/s, ratios (1.0 == 100%).  N2kDoubleNA means "not
 * available"; that key is still sent, with the N2K not-available value, so a
 * display shows "no data" rather than a stale number.
 */
struct tN2kBandGPerformance {
  double TargetTWA                 = N2kDoubleNA;
  double TargetBoatSpeed           = N2kDoubleNA;
  double PolarSpeed                = N2kDoubleNA;
  double PolarPerformance          = N2kDoubleNA;
  double VMGToWind                 = N2kDoubleNA;
  double VMGPerformance            = N2kDoubleNA;
  double OppositeTackTargetHeading = N2kDoubleNA;
};

/*************************************************************************//**
 * \brief Start a PGN 130824 message: PGN, priority and the B&G header.
 *        Append items with AppendN2kBandG*().
 */
void SetN2kBandGPGN130824(tN2kMsg &N2kMsg, unsigned char Priority=3);

// Append one item.  Return false if the key is out of range or the message is full.
bool AppendN2kBandGAngle(tN2kMsg &N2kMsg, tN2kBandGKey Key, double Radians);  // normalised to [0, 2pi)
bool AppendN2kBandGSpeed(tN2kMsg &N2kMsg, tN2kBandGKey Key, double MetersPerSecond);
bool AppendN2kBandGRatio(tN2kMsg &N2kMsg, tN2kBandGKey Key, double Ratio);
bool AppendN2kBandGRaw(tN2kMsg &N2kMsg, uint16_t Key, uint8_t Length, uint32_t Value);

/*************************************************************************//**
 * \brief Build a complete PGN 130824 with all tN2kBandGPerformance keys.
 */
void SetN2kBandGPerformance(tN2kMsg &N2kMsg, const tN2kBandGPerformance &Perf, unsigned char Priority=3);

/*************************************************************************//**
 * \brief Walk the items of a PGN 130824.
 *
 * Set Index=-1 before the first call.  Returns false when the message is not
 * a B&G 130824 or there are no more items.  Value holds the raw LE value.
 */
bool ParseN2kBandGPGN130824Item(const tN2kMsg &N2kMsg, int &Index, uint16_t &Key, uint8_t &Length, uint32_t &Value);

/*************************************************************************//**
 * \brief Decode the tN2kBandGPerformance keys from a PGN 130824.
 *
 * Keys not in the message are left unchanged.  Returns true if at least one
 * of them was found.
 */
bool ParseN2kBandGPerformance(const tN2kMsg &N2kMsg, tN2kBandGPerformance &Perf);

#endif
