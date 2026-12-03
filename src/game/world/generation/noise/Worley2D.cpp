//
// Created by bvasseur on 10/15/26.
//

#include "game/world/generation/noise/Worley2D.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

std::unordered_map<vec2i32, std::shared_ptr<ABiomeType>>	Noise::Worley2D::_biomeMap;


std::array<std::shared_ptr<ABiomeType>, 9> biomeList = {
	std::make_shared<Plains>(),
	std::make_shared<Forest>(),
	std::make_shared<Jungle>(),
	std::make_shared<Desert>(),
	std::make_shared<Mesa>(),
	std::make_shared<Mountain>(),
	std::make_shared<Ocean>(),
	std::make_shared<DeepOcean>(),
	std::make_shared<Taiga>(),
	// std::make_shared<SandBeach>(),
	// std::make_shared<RedSandBeach>(),
	// std::make_shared<GravelBeach>(),
};


/* ==================== METHODS ==================== */

// [(Forest, 0.5), (Desert, 0.2), ...] _k times (or less, or up to +3 with beaches and oceans (rare in big res))
std::vector<std::pair<std::shared_ptr<ABiomeType>, double>> Noise::Worley2D::sampleBiomes(const vec2d& pos) {
	std::unordered_map<std::shared_ptr<ABiomeType>, double> biomesMap; // to avoid duplicates
	std::vector<std::pair<std::shared_ptr<ABiomeType>, double>> possibleBiomesList; // to then sort them by distance

	const vec2d newPos = _warp(pos / _zoom);
	const vec2i32 cellPos = floor(newPos);

	for (const vec2i32& neighborOffset : _neighborOffsets) {
		const vec2i32	neighborPos	= cellPos + neighborOffset;
		const vec2d		cPos		= _cellPoint(vec2i32(neighborPos));
		const double	dist		= vec2d::dot(newPos - cPos, newPos - cPos);
		const auto		closeBiome	= _getBiomeType(neighborPos);
		if (closeBiome && (biomesMap.find(closeBiome) == biomesMap.end() || biomesMap[closeBiome] > dist))
			biomesMap[closeBiome] = dist;
	}

	for (const auto& [b, dist] : biomesMap)
		possibleBiomesList.push_back({b, dist});
	_transformToPercentage(possibleBiomesList);

	const Borders borders = _bordersAux(biomesMap);
	const double depth = _oceanDepth(borders);
	_handleOceans(depth, possibleBiomesList); // split the ocean's share between Ocean and DeepOcean
	_applyBeaches(possibleBiomesList, _beachFactor(borders), borders.nearestOther);	// split the coast's share between Ocean, Land and Beach
	return possibleBiomesList;
}

void	Noise::Worley2D::printTerm(const vec2d& size, const std::string& type) {
	_seed = 45;
	_zoom = 2.25; // the bigger the more zoomed in
	_sharpness = 3.; // The lower the blurriest
	_k = 9;
	_warpStrength = .9;
	_warpFreq = .8;
	_warpOctaves = 4;
	std::string str;
	const std::function<vec3i(vec2d)> getColor = [&](const vec2d &pos) -> vec3i {
		// if (std::fmod(pos.x() , 1.) < 0.00001 || std::fmod(pos.y() , 1.) < 0.00001 )
			// return vec3i(255, 0, 0);
		if (!type.compare("temperature"))
			return vec3i(std::abs(_temperature.sample_fbm(pos, 0.04 / _zoom, 3)) * 255);
		if (!type.compare("humidity"))
			return vec3i(std::abs(_humidity.sample_fbm(pos, 0.04 / _zoom, 3)) * 255);
		auto biomes = sampleBiomes(pos);
		vec3d total = 0;
		for (const auto& [b, percentage] : biomes) {
			// PRINT b->getName() << ", " << percentage ENDL;
			total += b->getTermColor() * percentage;
		}
		// PRINT "" ENDL;
		return (total);
	};

	for (double y = 0; y < size.y(); y += 0.0625) { // 2/32
		for (double x = 0; x < size.x(); x += 0.03125) { // 1/32
			vec3i color = getColor({x, y});
			str += RGB_BG + RGB_CODE_VEC(color);
			color = getColor({x, y + 0.03125});
			str += RGB_FG + RGB_CODE_VEC(color) + DBLOCK;
		}
		str += RESET "\n";
	}
	// str = "\033[" + std::to_string(size.y()) + "A\033[H" + str;
	PRINT str << RESET;
	for (auto& biome: biomeList)
		PRINT biome->getName() << ": [" RESET << (RGB_BG + RGB_CODE_VEC(vec3u8(biome->getTermColor()))) << " " RESET "]; ";
	PRINT "" ENDL;
}


/* ==================== PRIVATE METHODS ==================== */


vec2d Noise::Worley2D::_cellPoint(const vec2i32& cellPos) const {
	double key = Noise::rand1dTo1d(cellPos.y() * cellPos.x(), _seed / 45.5145);
	vec2d test = vec2d(
		cellPos.x() + Noise::rand1dTo1d(key, 78.233 * _seed),
		cellPos.y() + Noise::rand1dTo1d(cellPos.x() / key + _seed, key * 11.135 * _seed));
	return (test);
}

// smooth 2D value noise in [0,1]
double Noise::Worley2D::_valueNoise(const vec2d& p, double seed) const {
	const double ix = std::floor(p.x());
	const double iy = std::floor(p.y());
	double fx = p.x() - ix;
	double fy = p.y() - iy;

	// smoothstep so the interpolation has no visible grid creases
	fx = fx * fx * (3. - 2. * fx);
	fy = fy * fy * (3. - 2. * fy);

	auto corner = [&](double cx, double cy) {
		return Noise::rand1dTo1d(cx * 127.1 + cy * 311.7, seed);
	};

	const double a = corner(ix,      iy);
	const double b = corner(ix + 1., iy);
	const double c = corner(ix,      iy + 1.);
	const double d = corner(ix + 1., iy + 1.);

	const double top    = a + (b - a) * fx;
	const double bottom = c + (d - c) * fx;
	return top + (bottom - top) * fy;
}

// fractal Brownian motion: several octaves of value noise, normalized to [0,1]
double Noise::Worley2D::_fbm(const vec2d& p, double seed) const {
	double sum = 0., amp = 0.5, norm = 0., freq = 1.;
	for (int i = 0; i < _warpOctaves; ++i) {
		sum  += amp * _valueNoise(vec2d(p.x() * freq, p.y() * freq), seed + i * 17.31);
		norm += amp;
		amp  *= 0.5;   // gain
		freq *= 2.;    // lacunarity
	}
	return sum / norm;
}

vec2d Noise::Worley2D::_warp(const vec2d& p) const {
	if (_warpStrength == 0.) return p;

	const vec2d q(p.x() * _warpFreq, p.y() * _warpFreq);
	// two independent fbm fields, one per axis
	const double wx = _fbm(q, _seed * 0.37 + 11.);
	const double wy = _fbm(q, _seed * 0.73 + 53.);

	// remap [0,1] -> [-1,1] and scale
	return vec2d(p.x() + (wx * 2. - 1.) * _warpStrength,
				 p.y() + (wy * 2. - 1.) * _warpStrength);
}

std::shared_ptr<ABiomeType> Noise::Worley2D::_getBiomeType(const vec2i32& pos) {
	if (_biomeMap.find(pos) != _biomeMap.end()) return _biomeMap[pos];

	double temp	= _temperature.sample_turbulence_fbm(pos, 0.04 / _zoom, 3);
	double hum	= _humidity.sample_turbulence_fbm(pos, 0.04 / _zoom, 3);

	std::vector<std::shared_ptr<ABiomeType>> possibleBiomes;
	for (auto& biome: biomeList)
		if (biome->isValid(temp, hum))
			possibleBiomes.push_back(biome);

	// const u64 randomValue = Noise::rand1dTo1d(pos.y() * pos.x(), _seed / 25.95301) * 1000;
	// _biomeMap[pos] = biomeList[randomValue % biomeList.size()];
	u32 randomValue	= Noise::rand1dTo1d(_seed, hum * temp) * possibleBiomes.size();
	_biomeMap[pos]	= possibleBiomes[randomValue];
	return _biomeMap[pos];
}

void Noise::Worley2D::_transformToPercentage(std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>& biomes) {
	double sumWeights = 0.;

	std::sort(biomes.begin(), biomes.end(), [](const auto& a, const auto& b) { return (a.second < b.second); });
	if (_k < (short)biomes.size())
		biomes.erase(biomes.begin() + _k, biomes.end());
	for (auto& [b, dist] : biomes) { // get the weights of each close biome
		double weight = (dist < 1e-9) ? 1. : 1. / std::pow(dist, _sharpness);
		dist = weight;
		sumWeights += weight;
	}

	double erasedPercentages = 0;
	std::erase_if(biomes, [&](auto& pair) { // transforms to percentage and erases below threshold
		double& percentage = pair.second;
		percentage /= sumWeights;
		if (percentage < SMALLEST_PERCENTAGE_BIOME_ACCEPTANCE) {
			erasedPercentages += percentage;
			return true;
		}
		return false;
	});

	erasedPercentages /= biomes.size();
	for (auto& [b, percentage]: biomes) // redistributes erased percentages between remaining biomes
		percentage += erasedPercentages;
}

void Noise::Worley2D::_handleOceans(const double& depth, std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>& possibleBiomesList) const {
	if (depth <= 0.) return;
	auto it = std::find_if(possibleBiomesList.begin(), possibleBiomesList.end(),
		[](const auto& p) { return p.first->isWater(); });
	if (it != possibleBiomesList.end()) {
		const double deepShare = it->second * depth;
		it->second -= deepShare;
		if (deepShare > 0.)
			possibleBiomesList.push_back({biomeList[7], deepShare});
	}
}

static double smoothstep(double e0, double e1, double x) {
	const double t = std::clamp((x - e0) / (e1 - e0), 0., 1.);
	return t * t * (3. - 2. * t);
}


Borders Noise::Worley2D::_bordersAux(const std::unordered_map<std::shared_ptr<ABiomeType>, double>& biomesMap) const {
	Borders res;
	for (const auto& [b, dist] : biomesMap) {
		const double r = std::sqrt(dist);
		if (b->isWater()) res.rOcean = r;
		else if (r < res.rOther) { res.rOther = r; res.nearestOther = b; }
	}
	return res;
}

// Pass the result of _bordersAux to this function
double Noise::Worley2D::_oceanDepth(const Borders& borders) const {
	if (borders.rOcean < 0.) return 0.;                          // no ocean nearby
	if (std::isinf(borders.rOther)) return 1.;                   // nothing but ocean around
	return smoothstep(_deepStart, _deepEnd, (borders.rOther - borders.rOcean) * 0.5);
}

// 1 = exactly on an ocean/land border, 0 = far from any
// Pass the result of _bordersAux to this function
double Noise::Worley2D::_beachFactor(const Borders& borders) const {
	if (borders.rOcean < 0. || std::isinf(borders.rOther)) return 0.;   // need both an ocean and a land biome nearby
	const double s = (borders.rOcean - borders.rOther) * 0.5;           // >0 land side, <0 ocean side
	return s >= 0.
		? 1. - smoothstep(0., _beachLandWidth,  s)
		: 1. - smoothstep(0., _beachWaterWidth, -s);
}

void Noise::Worley2D::_applyBeaches(std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>& biomes,
									double beach, const std::shared_ptr<ABiomeType>& nearestLand) const {
	if (beach <= 0.) return;

	std::array<double, 4> share{};   // land percentage per beach kind
	double landTotal = 0.;
	for (const auto& [b, p] : biomes) {
		if (b->isWater()) continue;
		share[static_cast<size_t>(b->beachKind())] += p;
		landTotal += p;
	}
	if (landTotal <= 0.) {           // land biomes were cut from the list: use the nearest one
		if (!nearestLand) return;
		share[static_cast<size_t>(nearestLand->beachKind())] = 1.;
		landTotal = 1.;
	}

	const double beachable = share[1] + share[2] + share[3];   // everything except None
	if (beachable <= 0.) return;

	// land biomes without a beach (None) reduce the beach strength instead of turning into sand
	const double effective = beach * beachable / landTotal;

	for (auto& [b, p] : biomes)
		p *= (1. - effective);
	for (size_t k = 1; k < _beaches.size(); ++k)
		if (share[k] > 0.)
			biomes.push_back({_beaches[k], effective * share[k] / beachable});
}
