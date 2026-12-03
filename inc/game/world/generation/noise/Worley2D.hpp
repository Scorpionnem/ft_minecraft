//
// Created by bvasseur on 10/14/26.
//

#ifndef MINECRAFT_WORLEY2D_HPP
# define MINECRAFT_WORLEY2D_HPP

# include <bit>      // std::rotl (C++20)
# include <cstdint>
# include <array>
# include <functional>
# include <algorithm>
# include <memory>
# include <set>

# include "colors.hpp"
# include "math/math.hpp"
# include "game/world/generation/Biomes/ABiomeType.hpp"
# include "game/world/generation/noise/Perlin2D.hpp"
# include "game/world/generation/noise/White.hpp"

# define SMALLEST_PERCENTAGE_BIOME_ACCEPTANCE .00 // TODO : move this to global settings file

struct Borders {
	double rOcean = -1.;
	double rOther = std::numeric_limits<double>::infinity();
	std::shared_ptr<ABiomeType> nearestOther;
};

namespace Noise {
class Worley2D {
public:
	Worley2D(const int seed = 666777) : _seed(seed), _zoom(1.25), _sharpness(5), _k(2), _temperature (seed + 6104.781),
		_humidity (seed + 147.22) {

	};
	~Worley2D() = default;

	std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>	sampleBiomes(const vec2d& pos);

	void	printTerm(const vec2d& size, const std::string& type = "map");

private:
	vec2d	_cellPoint(const vec2i32& cellPos) const;
	double	_valueNoise(const vec2d& p, double seed) const;
	double	_fbm(const vec2d& p, double seed) const;
	vec2d	_warp(const vec2d& p) const;

	std::shared_ptr<ABiomeType> _getBiomeType(const vec2i32& pos);
	void						_transformToPercentage(std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>& biomes);
	void						_handleOceans(const double& depth,
									std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>& possibleBiomesList) const;
	Borders						_bordersAux(const std::unordered_map<std::shared_ptr<ABiomeType>, double>& biomesMap) const;
	double						_oceanDepth(const Borders& borders)	const; // 0:on an ocean border, 1:deep inside the ocean
	double						_beachFactor(const Borders& borders)	const;
	void						_applyBeaches(std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>& biomes,
									double beach, const std::shared_ptr<ABiomeType>& nearestLand) const;

	std::array<std::shared_ptr<ABiomeType>, 4> _beaches = {
		nullptr,                          // BeachKind::None
		std::make_shared<SandBeach>(),
		std::make_shared<RedSandBeach>(),
		std::make_shared<GravelBeach>(),
	};

	const std::array<vec2i, 9> _neighborOffsets = {
		vec2i(-1, -1),
		vec2i(-1, -0),
		vec2i(-1,  1),
		vec2i( 0, -1),
		vec2i( 0,  0),
		vec2i( 0,  1),
		vec2i( 1, -1),
		vec2i( 1,  0),
		vec2i( 1,  1)
	};

	double _warpStrength = 0.;   // in cells; 0 = no warp (current behavior)
	double _warpFreq     = 0.5;  // how fast the warp varies, in cells
	int    _warpOctaves  = 4;

	static std::unordered_map<vec2i32, std::shared_ptr<ABiomeType>>	_biomeMap;
	static std::unordered_map<std::string, std::function<std::shared_ptr<ABiomeType>(void)>> _isValid;
	u32		_seed;
	float	_zoom; // the bigger the more zoomed in
	float	_sharpness; // The lower the blurriest
	short	_k;

	double _deepStart = 0.12;  // border distance (in cells) where DeepOcean starts to appear
	double _deepEnd   = 0.5;  // border distance where it's fully DeepOcean
	double _beachLandWidth  = 0.19;  // beach extent on the land side (in cells)
	double _beachWaterWidth = 0.19;  // beach extent on the ocean side

	Noise::Perlin2D _temperature;
	Noise::Perlin2D _humidity;
};
};

#endif //MINECRAFT_WORLEY2D_HPP