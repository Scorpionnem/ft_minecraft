//
// Created by bvasseur on 10/15/26.
//

#include "game/world/generation/noise/Worley2D.hpp"


/* ==================== PUBLIC METHODS ==================== */


// smooth 2D value noise in [0,1]
double Noise::Worley2D::valueNoise(const vec2d& pos, u32 seedOffset) const {
	const double ix = std::floor(pos.x());
	const double iy = std::floor(pos.y());
	double fx = pos.x() - ix;
	double fy = pos.y() - iy;

	// smoothstep so the interpolation has no visible grid creases
	fx = fx * fx * (3. - 2. * fx);
	fy = fy * fy * (3. - 2. * fy);

	auto corner = [&](double cx, double cy) {
		return Noise::rand1dTo1d(cx * 127.1 + cy * 311.7, _seed + seedOffset);
	};

	const double a = corner(ix,      iy);
	const double b = corner(ix + 1., iy);
	const double c = corner(ix,      iy + 1.);
	const double d = corner(ix + 1., iy + 1.);

	const double top    = a + (b - a) * fx;
	const double bottom = c + (d - c) * fx;
	return top + (bottom - top) * fy;
}

vec2d Noise::Worley2D::warp(const vec2d& pos) const {
	if (_warpStrength == 0.) return pos;

	const vec2d q(pos.x() * _warpFreq, pos.y() * _warpFreq);
	// two independent fbm fields, one per axis
	const double wx = fbm(q, _seed * 0.37 + 11.);
	const double wy = fbm(q, _seed * 0.73 + 53.);

	// remap [0,1] -> [-1,1] and scale
	return vec2d(pos.x() + (wx * 2. - 1.) * _warpStrength,
				 pos.y() + (wy * 2. - 1.) * _warpStrength);
}

vec2d Noise::Worley2D::cellPoint(const vec2i32& cellPos) const {
	const double key = Noise::rand1dTo1d(cellPos.y() * cellPos.x(), _seed / 45.5145);
	return {
		cellPos.x() + Noise::rand1dTo1d(key, 78.233 * _seed),
		cellPos.y() + Noise::rand1dTo1d(cellPos.x() / key + _seed, key * 11.135 * _seed)
	};
}

// fractal Brownian motion: several octaves of value noise, normalized to [0,1]
double Noise::Worley2D::fbm(const vec2d& pos, double seed) const {
	double sum = 0., amp = 0.5, norm = 0., freq = 1.;
	for (int i = 0; i < _warpOctaves; ++i) {
		sum  += amp * valueNoise(vec2d(pos.x() * freq, pos.y() * freq), seed + i * 17.31);
		norm += amp;
		amp  *= 0.5;   // gain
		freq *= 2.;    // lacunarity
	}
	return sum / norm;
}
