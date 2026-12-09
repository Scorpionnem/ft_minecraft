//
// Created by bvasseur on 10/14/26.
//

#ifndef MINECRAFT_WORLEY2D_HPP
# define MINECRAFT_WORLEY2D_HPP

# include <memory>

# include "math/math.hpp"
# include "game/world/generation/noise/White.hpp"


namespace Noise {
class Worley2D {
public:
	Worley2D(const int seed = 666777) : _seed(seed) {}
	~Worley2D() = default;

/*
 * Returns a Worley like noise.
 *
 * @param pos in decimals
 * @return double in range [0, 1]
 */
	double			valueNoise	(const vec2d& pos, u32 seedOffset = 0)	const;
/*
 * Returns a Worley like noise that was passed to fractal function.
 *
 * @param pos in decimals
 * @return double in range [-1, 1]
 */
	vec2d			warp		(const vec2d& pos)				const;
/*
 * Returns where the point is located in the cell. This is deterministic.
 *
 * @param pos in decimals
 * @return double in range cellPos + [0, 1]
 */
	vec2d			cellPoint	(const vec2i32& cellPos)		const;
	double			fbm			(const vec2d& pos, double seed)	const;

private:

	u32		_seed;

	double _warpStrength = 0.9;   // in cells; 0 = no warp
	double _warpFreq     = 0.8;  // how fast the warp varies, in cells
	int    _warpOctaves  = 4;
};
};

#endif //MINECRAFT_WORLEY2D_HPP