#pragma once
#include <cmath>

// 二维向量类，用于处理游戏中的位置和向量运算

class pos {

private:
	float x = 0;
	float y = 0;

public:
	pos() {};
	~pos() {};

	pos(float x, float y)
		: x(x), y(y) {
	}

	// 获取和设置 x 坐标
	float get_x() const { return x; }
	void set_x(float val) { x = val; }

	// 获取和设置 y 坐标
	float get_y() const { return y; }
	void set_y(float val) { y = val; }

	pos operator+(const pos& p) const
	{
		return pos(x + p.x, y + p.y);
	}

	void operator+=(const pos& p)
	{
		x += p.x, y += p.y;
	}

	void operator-=(const pos& p)
	{
		x -= p.x, y -= p.y;
	}

	pos operator-(const pos& p) const
	{
		return pos(x - p.x, y - p.y);
	}

	float operator*(const pos& p) const
	{
		return x * p.x + y * p.y;
	}

	pos operator*(float val) const
	{
		return pos(x * val, y * val);
	}

	void operator*=(float val)
	{
		x *= val, y *= val;
	}

	float length()
	{
		return sqrt(x * x + y * y);
	}

	pos normalize()
	{
		float len = length();

		if (len == 0)
			return pos(0, 0);

		return pos(x / len, y / len);
	}
};