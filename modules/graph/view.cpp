module;

#include <array>
#include <cmath>

export module graph : view;

import algebra;

namespace tire {

export enum class ViewMoveBits {
    //
    NONE,
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    UP,
    DOWN
};

constexpr auto d_rlevationBound{ 80.0f };

constexpr auto d_viewDefaultEye = std::array<float, 3>{ 0.0f, -5.0f / 64.0f, 22.0f / 64.0f };
constexpr auto d_viewDefaultAzimuth = float{ 90.0f };
constexpr auto d_viewDefaultElevation = float{ 0.0f };
constexpr auto d_viewDefaultFov = float{ 85.0f };
constexpr auto d_viewDefaultAspect = float{ 16.0f / 9.0f };
constexpr auto d_viewDefaultNcp = float{ 0.1f };
constexpr auto d_viewDefaultFcp = float{ 100.0f };
constexpr auto d_viewDefaultSpeed = float{ 2.0f };

// ============================================================================
// =================== View ==============================================
// ============================================================================

export struct View final {
public:
    View() = default;

    View( const View& other ) = delete;
    View( View&& other ) = delete;

    auto operator=( const View& other ) -> View& = delete;
    auto operator=( View&& other ) -> View& = delete;

    ~View() = default;

    auto rotate( float azimuthOffset, float elevationOffset ) -> void {
        _azimuth += azimuthOffset;

        if ( ( _azimuth > 360.0f ) || ( _azimuth < -360.0f ) ) {
            _azimuth = 0.0f;
        }

        _elevation += elevationOffset;

        if ( _elevation > d_rlevationBound ) {
            _elevation = d_rlevationBound;
        }

        if ( _elevation < -d_rlevationBound ) {
            _elevation = -d_rlevationBound;
        }
    }

    auto setMoveBit( ViewMoveBits bit ) -> void {
        //
        _moveMask |= 1u << static_cast<unsigned>( bit );
    }

    auto unsetMoveBit( ViewMoveBits bit ) -> void {
        //
        _moveMask &= ~( 1u << static_cast<unsigned>( bit ) );
    }

    auto unsetMoveAll() -> void {
        //
        _moveMask = 0u;
    }

    auto traverse( float dt ) -> void {
        updateBasis();

        auto velocity = algebra::vector3f{};

        if ( ( _moveMask & ( 1u << static_cast<unsigned>( ViewMoveBits::FORWARD ) ) ) != 0u ) {
            velocity += _look;
        }

        if ( ( _moveMask & ( 1u << static_cast<unsigned>( ViewMoveBits::BACKWARD ) ) ) != 0u ) {
            velocity -= _look;
        }

        if ( ( _moveMask & ( 1u << static_cast<unsigned>( ViewMoveBits::RIGHT ) ) ) != 0u ) {
            velocity += _right;
        }

        if ( ( _moveMask & ( 1u << static_cast<unsigned>( ViewMoveBits::LEFT ) ) ) != 0u ) {
            velocity -= _right;
        }

        velocity.normalizeSelf();

        _eye += velocity.scale( _speed * dt );
    }

    auto viewMatrix() -> algebra::matrix4f {
        updateBasis();

        auto view = algebra::matrix4f{};
        view.lookAt( _eye, _eye + _look, _zenith );

        return view;
    }

    [[nodiscard]]
    auto projectionMatrix() const -> algebra::matrix4f {
        //
        return algebra::perspective<float>( _fov, _aspect, _ncp, _fcp );
    }

    [[nodiscard]]
    auto fov() const -> float {
        //
        return _fov;
    }

    auto setFov( float value ) -> void {
        //
        _fov = value;
    }

    [[nodiscard]]
    auto aspect() const -> float {
        //
        return _aspect;
    }

    auto setAspect( float value ) -> void {
        //
        _aspect = value;
    }

    [[nodiscard]]
    auto ncp() const -> float {
        //
        return _ncp;
    }

    auto setNcp( float value ) -> void {
        //
        _ncp = value;
    }

    [[nodiscard]]
    auto fcp() const -> float {
        //
        return _fcp;
    }

    auto setFcp( float value ) -> void {
        //
        _fcp = value;
    }

    [[nodiscard]]
    auto speed() const -> float {
        //
        return _speed;
    }

    auto setSpeed( float value ) -> void {
        //
        _speed = value;
    }

    [[nodiscard]]
    auto eye() const -> algebra::vector3f {
        //
        return _eye;
    }

    auto setEye( algebra::vector3f value ) -> void {
        //
        _eye = value;
    }

    [[nodiscard]]
    auto zenith() const -> algebra::vector3f {
        //
        return _zenith;
    }

    auto setZenith( algebra::vector3f value ) -> void {
        //
        _zenith = value;
    }

    [[nodiscard]]
    auto azimuth() const -> float {
        //
        return _azimuth;
    }

    auto setAzimuth( float value ) -> void {
        //
        _azimuth = value;
    }

    [[nodiscard]]
    auto elevation() const -> float {
        //
        return _elevation;
    }

    auto setElevation( float value ) -> void {
        //
        _elevation = value;
    }

    [[nodiscard]]
    auto roll() const -> float {
        //
        return _roll;
    }

    auto setRoll( float value ) -> void {
        //
        _roll = value;
    }

    [[nodiscard]]
    auto right() const -> algebra::vector3f {
        //
        return _right;
    }

    [[nodiscard]]
    auto look() const -> algebra::vector3f {
        //
        return _look;
    }

private:
    auto updateBasis() -> void {
        const auto azimuthRad = algebra::degToRad( _azimuth );
        const auto elevationRad = algebra::degToRad( _elevation );

        const auto sinAzimuth = std::sin( azimuthRad );
        const auto cosAzimuth = std::cos( azimuthRad );
        const auto sinElevation = std::sin( elevationRad );
        const auto cosElevation = std::cos( elevationRad );

        // right-handed: +x right, +y ahead, +z up
        _look = algebra::vector3f{ cosElevation * sinAzimuth, cosElevation * cosAzimuth, sinElevation };
        _right = algebra::vector3f{ cosAzimuth, -sinAzimuth, 0.0f };
    }

private:
    float _fov{ d_viewDefaultFov };
    float _aspect{ d_viewDefaultAspect };
    float _ncp{ d_viewDefaultNcp };
    float _fcp{ d_viewDefaultFcp };
    float _speed{ d_viewDefaultSpeed };

    algebra::vector3f _eye{ d_viewDefaultEye };
    algebra::vector3f _look{ 0.0f, 1.0f, 0.0f };

    algebra::vector3f _zenith{ 0.0f, 0.0f, 1.0f };
    algebra::vector3f _right{ -1.0f, 0.0f, 0.0f };

    float _azimuth{ d_viewDefaultAzimuth };
    float _elevation{ d_viewDefaultElevation };
    float _roll{};

    unsigned _moveMask{};
};

}  // namespace tire
