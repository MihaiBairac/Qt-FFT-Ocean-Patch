/* Author: BAIRAC MIHAI */

#ifndef CAMERA_H
#define CAMERA_H

#include <QVector3D>
#include <QMatrix4x4>
#include <QString>

////////// Free Flying Camera with optional constrains /////////

class GlobalConfig;

/*
 FPS Free Camera implementation
 Used on several purposes, not only as a viewing camera,
 but also for observation, debugging and projection of the ocean grid

 based on : http://www.opengl-tutorial.org/beginners-tutorials/tutorial-6-keyboard-and-mouse/
 and on http://www.opengl-tutorial.org/beginners-tutorials/tutorial-6-keyboard-and-mouse/ 

 9.005 Are OpenGL matrices column-major or row-major?
 For programming purposes, OpenGL matrices are 16-value arrays with base vectors laid out contiguously in memory.
 The translation components occupy the 13th, 14th, and 15th elements of the 16-element matrix, where indices are
 numbered from 1 to 16 as described in section 2.11.2 of the OpenGL 2.1 Specification.
 Column-major versus row-major is purely a notational convention. Note that post-multiplying with column-major
 matrices produces the same result as pre-multiplying with row-major matrices. The OpenGL Specification and the OpenGL
 Reference Manual both use column-major notation. You can use any notation, as long as it's clearly stated.

 Sadly, the use of column-major format in the spec and blue book has resulted in endless confusion in the OpenGL
 programming community. Column-major notation suggests that matrices are not laid out in memory as a programmer would expect.

 More info here:  http://stackoverflow.com/questions/17717600/confusion-between-c-and-opengl-matrix-order-row-major-vs-column-major

  !!! ORDERING CONVENTION
  GLM uses column major ordering by default, and all vectors are represented as column vectors.
  !!!
  
  NOTE! By default glm::lookAt() uses a right hand system which suits our needs as OpenGL is right handed !!!
*/

/*
 * QT 3D module has its matrices and vector follwoing the column-major order and right hand system tailore for the OpenGL needs.
 */

class Camera
{
public:
	enum CAMERA_DIRECTIONS
	{
		CD_FORWARD = 0,
		CD_BACKWARD,
		CD_RIGHT,
		CD_LEFT,
		CD_UP,
		CD_DOWN,
		CD_COUNT
	};

	//// Methods ////
	Camera(void);
	Camera(const Camera& i_Camera);
	Camera& operator= (const Camera& i_Camera);
	~Camera(void);

	void UpdateViewMatrix(void);
	void UpdatePerspectiveProjectionMatrix(int i_Fovy, float i_Aspect, float i_ZNear, float i_ZFar);
    void UpdateOrtographicProjectionMatrix(float i_Left, float i_Right, float i_Bottom, float i_Top, float i_ZNear, float i_ZFar);
	void UpdateOrientationWithMouse(float i_Dx, float i_Dy);
	void UpdatePositionWithKeyboard(float i_Value, Camera::CAMERA_DIRECTIONS i_Dir);

    void SetFrontViewOnly(bool i_Value) { m_FrontViewOnly = i_Value; }
    void SetTopViewOnly(bool i_Value) { m_TopViewOnly = i_Value; }
    void SetLeftViewOnly(bool i_Value) { m_LeftViewOnly = i_Value; }

	//// Getters ////
    const QVector3D& GetPosition(void) const;
	float GetAltitude(void) const;
    const QVector3D& GetForward(void) const;
    const QVector3D& GetRight(void) const;
    const QVector3D& GetUp(void) const;

	float GetPitch(void) const;
	float GetYaw(void) const;
	int GetFOV(void) const;

    const QMatrix4x4& GetProjectionViewMatrix(void) const;
    const QMatrix4x4& GetProjectionMatrix(void) const;
    const QMatrix4x4& GetViewMatrix(void) const;

    const QMatrix4x4& GetInverseViewMatrix() const;
    const QMatrix4x4& GetInverseProjectionMatrix() const;
    const QMatrix4x4& GetInverseProjectionViewMatrix() const;

	//// Setters ////
    void SetPosition(const QVector3D& i_Position);
	void SetAltitude(float i_Altitude);
    void SetForward(const QVector3D& i_Forward);
    void SetRight(const QVector3D& i_Right);
    void SetUp(const QVector3D& i_Up);

	void SetFOV(int i_FOV);
	void ResetFOV(void);

    void SetProjectionMatrix(const QMatrix4x4& i_ProjectionMatrix);

    bool IsPerspectiveView() const { return ! (m_FrontViewOnly || m_TopViewOnly || m_LeftViewOnly); }
    bool IsFrontViewOnly() const { return m_FrontViewOnly; }
    bool IsTopViewOnly() const { return m_TopViewOnly; }
    bool IsLeftViewOnly() const { return m_LeftViewOnly; }

private:
	//// Variables ////
    QString m_Name;

	// POSITION, TARGET
	// glm types self init !!!
    QVector3D m_Position; // position in world space
    QVector3D m_Forward;
    QVector3D m_Right;
    QVector3D m_Up;

	// ORIENTATION
	float m_Pitch;
	float m_Yaw;

	// MATRICES
	// glm types self init !!!
    QMatrix4x4 m_View; // world -> camera
    QMatrix4x4 m_Projection; // camera -> clip
    QMatrix4x4 m_ProjectionView; // world -> clip

    QMatrix4x4 m_InverseView; // camera -> world
    QMatrix4x4 m_InverseProjection; // clip -> camera
    QMatrix4x4 m_InverseProjectionView; // clip -> world

	// Projection
	int m_FOVy, m_InitialFOVy;
	float m_ZNear;
	float m_ZFar;

    bool m_FrontViewOnly = false;
    bool m_TopViewOnly = false;
    bool m_LeftViewOnly = false;
};

#endif /* CAMERA_H */
