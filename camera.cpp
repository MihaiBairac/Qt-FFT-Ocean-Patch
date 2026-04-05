/* Author: BAIRAC MIHAI */

#include "camera.h"
#include "mathhelper.h"
#include <math.h>

Camera::Camera ( void )
    : m_Position(QVector3D(0.0f, 0.0f, 0.0f)), m_Forward(QVector3D(0.0f, 0.0f, -1.0f)),
      m_Right(QVector3D(+1.0f, 0.0f, 0.0f)), m_Up(QVector3D(0.0f, +1.0f, 0.0f)),
      m_Pitch(0.0f), m_Yaw(PI), m_FOVy(0), m_InitialFOVy(0), m_ZNear(0.0f), m_ZFar(0.0f)
{
    qDebug() << "Camera successfully created!";
}

Camera::~Camera ( void )
{
    qDebug() << "Camera successfully destroyed!";
}


void Camera::UpdateViewMatrix ( void )
{
	// m_Position + m_Forward - creates the target camera is looking at
    m_View.setToIdentity();
    m_View.lookAt(m_Position, m_Position + m_Forward, m_Up);

	m_ProjectionView = m_Projection * m_View;
}

void Camera::UpdatePerspectiveProjectionMatrix ( int i_Fovy, float i_Aspect, float i_ZNear, float i_ZFar )
{
	assert(i_Fovy > 0);
	assert(i_Aspect > 0);
	assert(i_ZNear > 0);
	assert(i_ZFar > 0);

    m_Projection.setToIdentity();
    m_Projection.perspective(static_cast<float>(i_Fovy), i_Aspect, i_ZNear, i_ZFar);

    m_ProjectionView = m_Projection * m_View;

    // the view matrix is orthogonal so it's inverse is actually it's transpose
    m_InverseView = m_View.transposed();
    m_InverseProjection = m_Projection.inverted();
    // projection * view matrix is NOT orthogonal
    m_InverseProjectionView = m_ProjectionView.inverted();
}

void Camera::UpdateOrtographicProjectionMatrix (float i_Left, float i_Right, float i_Bottom, float i_Top, float i_ZNear, float i_ZFar)
{
    //assert(i_Left > 0);
    // assert(i_Right > 0);
    // assert(i_Bottom != 0);
    // assert(i_Top > 0);
    // assert(i_ZNear > 0);
    // assert(i_ZFar > 0);

    m_Projection.setToIdentity();
    m_Projection.ortho(i_Left, i_Right, i_Bottom, i_Top, i_ZNear, i_ZFar);

    m_ProjectionView = m_Projection * m_View;

    // the view matrix is orthogonal so it's inverse is actually it's transpose
    m_InverseView = m_View.transposed();
    m_InverseProjection = m_Projection.inverted();
    // projection * view matrix is NOT orthogonal
    m_InverseProjectionView = m_ProjectionView.inverted();
}

void Camera::UpdateOrientationWithMouse ( float i_Dx, float i_Dy )
{
    const float half_pi = PI / 2;
	//pitch & yaw angles are in RADIANS

	// we compute pitch and yaw angles directly in radians, so no convertion is necessary!
	m_Pitch += i_Dy;
	m_Yaw += i_Dx;

    // First Person Camera

    // limit the pitch angle
    if (m_Pitch > half_pi) m_Pitch = half_pi;
    if (m_Pitch < - half_pi) m_Pitch = - half_pi;

    if (m_LeftViewOnly)
    {
        m_Yaw += PI/2;
        m_Pitch = 0.0f;
    }

    // we convert the polar spherical coordinates to cartesian coordinates
    m_Forward.setX(cos(m_Pitch) * sin(m_Yaw));
    m_Forward.setY(sin(m_Pitch));
    m_Forward.setZ(cos(m_Pitch) * cos(m_Yaw));
    m_Forward.normalize();

    m_Right.setX(sin(m_Yaw - half_pi));
    m_Right.setY(0.0f);
    m_Right.setZ(cos(m_Yaw - half_pi));
    m_Right.normalize();

    if (m_FrontViewOnly)
    {
        m_Forward = QVector3D(0.0f, 0.0f, -1.0f);
    }
    if (m_TopViewOnly)
    {
        m_Forward = QVector3D(0.0f, -1.0f, 0.0f);
    }

    m_Up = QVector3D::crossProduct(m_Right, m_Forward);
}

void Camera::UpdatePositionWithKeyboard ( float i_Value, Camera::CAMERA_DIRECTIONS i_Dir )
{
    QVector3D deltaMove(0.0f, 0.0f, 0.0f);

	if (i_Dir == CAMERA_DIRECTIONS::CD_FORWARD) deltaMove = m_Forward * i_Value;
	if (i_Dir == CAMERA_DIRECTIONS::CD_BACKWARD) deltaMove = m_Forward * -i_Value;
	if (i_Dir == CAMERA_DIRECTIONS::CD_RIGHT) deltaMove = m_Right * i_Value;
	if (i_Dir == CAMERA_DIRECTIONS::CD_LEFT) deltaMove = m_Right * -i_Value;
	if (i_Dir == CAMERA_DIRECTIONS::CD_UP) deltaMove = m_Up * i_Value;
	if (i_Dir == CAMERA_DIRECTIONS::CD_DOWN) deltaMove = m_Up * -i_Value;

	m_Position += deltaMove;

    //qDebug() << "Camera pos: " << m_Position.x() << m_Position.y() << m_Position.z();
}

const QVector3D& Camera::GetPosition ( void ) const
{
    return m_Position;
}

float Camera::GetAltitude ( void ) const
{
    return m_Position.y();
}

const QVector3D& Camera::GetForward ( void ) const
{
    return m_Forward;
}

const QVector3D& Camera::GetRight ( void ) const
{
    return m_Right;
}

const QVector3D& Camera::GetUp ( void ) const
{
    return m_Up;
}

float Camera::GetPitch ( void ) const
{
    return m_Pitch;
}

float Camera::GetYaw ( void ) const
{
    return m_Yaw;
}

int Camera::GetFOV ( void ) const
{
    return m_FOVy;
}

const QMatrix4x4& Camera::GetProjectionViewMatrix ( void ) const
{
    return m_ProjectionView;
}

const QMatrix4x4& Camera::GetProjectionMatrix ( void ) const
{
    return m_Projection;
}

const QMatrix4x4& Camera::GetViewMatrix ( void ) const
{
    return m_View;
}

const QMatrix4x4& Camera::GetInverseViewMatrix() const
{
    return m_InverseView;
}

const QMatrix4x4& Camera::GetInverseProjectionMatrix() const
{
    return m_InverseProjection;
}

const QMatrix4x4& Camera::GetInverseProjectionViewMatrix() const
{
    return m_InverseProjectionView;
}

void Camera::SetPosition ( const QVector3D& i_Position )
{
	m_Position = i_Position;
}

void Camera::SetForward ( const QVector3D& i_Forward )
{
	m_Forward = i_Forward;
}

void Camera::SetRight ( const QVector3D& i_Right )
{
	m_Right = i_Right;
}

void Camera::SetUp ( const QVector3D& i_Up )
{
	m_Up = i_Up;
}

void Camera::SetFOV ( int i_FOV )
{
	m_FOVy = i_FOV;
}

void Camera::ResetFOV ( void )
{
	m_FOVy = m_InitialFOVy;
}
