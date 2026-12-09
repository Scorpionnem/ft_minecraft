//
// Created by bvasseur on 10/16/26.
//

#ifndef MINECRAFT_ABIOMETYPE_HPP
# define MINECRAFT_ABIOMETYPE_HPP

# include "../../../../../lib/mbl/inc/math/vec.hpp"
# include "math/math.hpp"

enum class BeachKind { None, Sand, RedSand, Gravel };

class ABiomeType {
public:
	ABiomeType() {};
	ABiomeType(std::string name) : _name(name) {};
	virtual ~ABiomeType() = default;

	virtual vec3d		getTermColor() = 0;

	virtual BeachKind	beachKind() const { return BeachKind::Sand; } // default
	virtual bool		isWater()	const { return false; } // default
	virtual bool		isValid(const double& temperature, const double& humidity = 0.) = 0;
	std::string getName()	{ return _name; }

private:
	std::string _name;
};


class Plains final : public ABiomeType {
public:
	Plains() : ABiomeType("Plains") {};
	~Plains() = default;

	vec3d	getTermColor()	override { return vec3d{23, 235, 23}; }

	bool	isValid(const double& temperature, const double& humidity)	override
		{ (void)temperature; (void)humidity; return true; }
};

class Forest final : public ABiomeType {
public:
	Forest() : ABiomeType("Forest")  {};
	~Forest() = default;

	vec3d	getTermColor() override { return vec3d{55, 130, 55}; }

	bool	isValid(const double& temperature, const double& humidity)	override
		{ (void)temperature; (void)humidity; return true; }
};

class Jungle final : public ABiomeType {
public:
	Jungle() : ABiomeType("Jungle")  {};
	~Jungle() = default;

	vec3d	getTermColor() override { return vec3d{38, 94, 0}; }

	bool	isValid(const double& temperature, const double& humidity)	override
		{ return temperature > 0.2 && humidity > 0.15; }
};

class Desert final : public ABiomeType {
public:
	Desert() : ABiomeType("Desert") {};
	~Desert() = default;

	vec3d	getTermColor() override { return vec3d{204, 195, 31}; }

	bool	isValid(const double& temperature, const double& humidity)	override
		{ return temperature > 0.275 && humidity < 0.35; }
};

class Mesa final : public ABiomeType {
public:
	Mesa() : ABiomeType("Mesa") {};
	~Mesa() = default;

	vec3d		getTermColor()		override { return vec3d{235, 133, 16}; }

	BeachKind	beachKind()	const	override { return BeachKind::RedSand; }
	bool		isValid(const double& temperature, const double& humidity)	override
		{ (void)humidity; return temperature > 0.275; }
};

class Mountain final : public ABiomeType {
public:
	Mountain() : ABiomeType("Mountain")  {};
	~Mountain() = default;

	vec3d	getTermColor()			override { return vec3d{166, 113, 15}; }

	BeachKind	beachKind()	const	override { return BeachKind::None; }
	bool	isValid(const double& temperature, const double& humidity)	override
		{ (void)temperature; (void)humidity; return true; }
};

class Ocean final : public ABiomeType {
public:
	Ocean() : ABiomeType("Ocean")  {};
	~Ocean() = default;

	vec3d	getTermColor()	override { return vec3d{17, 108, 212}; }

	bool	isWater() const	override { return true; }
	bool	isValid(const double& temperature, const double& humidity)	override
		{ (void)temperature; (void)humidity; return true; }
};

class DeepOcean final : public ABiomeType {
public:
	DeepOcean() : ABiomeType("DeepOcean")  {};
	~DeepOcean() = default;

	vec3d	getTermColor()	override { return vec3d{16, 8, 168}; }

	bool	isWater() const	override { return true; }
	bool	isValid(const double& temperature, const double& humidity)	override
		{ (void)temperature; (void)humidity; return false; }
};

class Taiga final : public ABiomeType {
public:
	Taiga() : ABiomeType("Taiga")  {};
	~Taiga() = default;

	vec3d		getTermColor()		override { return vec3d{218, 242, 245}; }

	BeachKind	beachKind()	const	override { return BeachKind::Gravel; }
	bool		isValid(const double& temperature, const double& humidity)	override
		{ (void)humidity; return temperature < 0.095; }
};

class SandBeach final : public ABiomeType {
public:
	SandBeach() : ABiomeType("SandBeach")  {};
	~SandBeach() = default;

	vec3d	getTermColor() override { return vec3d{255, 221, 0}; }

	bool	isValid(const double& temperature, const double& humidity)	override
		{ (void)temperature; (void)humidity; return false; }
};

class RedSandBeach final : public ABiomeType {
public:
	RedSandBeach() : ABiomeType("RedSandBeach")  {};
	~RedSandBeach() = default;

	vec3d	getTermColor() override { return vec3d{222, 74, 44}; }

	bool	isValid(const double& temperature, const double& humidity)	override
		{ (void)temperature; (void)humidity; return false; }
};

class GravelBeach final : public ABiomeType {
public:
	GravelBeach() : ABiomeType("GravelBeach")  {};
	~GravelBeach() = default;

	vec3d	getTermColor() override { return vec3d{31, 30, 29}; }

	bool	isValid(const double& temperature, const double& humidity)	override
		{ (void)temperature; (void)humidity; return false; }
};

class River final : public ABiomeType {
public:
	River() : ABiomeType("River")  {};
	~River() = default;

	vec3d	getTermColor() override { return vec3d{17, 230, 245}; }

	bool	isValid(const double& temperature, const double& humidity)	override
	{ (void)temperature; (void)humidity; return false; }
};

#endif //MINECRAFT_ABIOMETYPE_HPP