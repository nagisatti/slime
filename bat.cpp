#include "bat.h"
#include "collision.h"
#include "map.h"
#include "sprite.h"
#include "player.h"
#include "camera2d.h"


static constexpr float COLLISION_MARGIN{ 0.01f };//‰¡‚Ì“–‚½‚è”»’è‚ÌŽž‚¾‚¯A‚‚³‚ð­‚µ¬‚³‚­‚·‚é—Ê


void Bat::UpdateBehavior()
{
	const float dt = ENEMY_FRAME_TIME;
	m_animTimer++;
	if (m_animTimer >= 10)
	{
		m_animTimer = 0;
		m_animFrame++;

		if (m_animFrame >= 2)
		{
			m_animFrame = 0;
		}
	}
	Player* player = GetPlayer();

	if (player == nullptr)
	{
		return;
	}
	XMFLOAT2 enemyPosition = GetPos();
	XMFLOAT2 playerPosition = player->GetPos();

	float distanceX = playerPosition.x - enemyPosition.x;
	float distanceY = playerPosition.y - enemyPosition.y;
	float distance = sqrtf(distanceX * distanceX + distanceY * distanceY);

	switch (GetState())
	{
	case IDLE:

		if (distance <= m_detectionRange)
		{
			SetState(MOVE);
		}
		break;
	case MOVE:

		StartAttack(playerPosition, dt);

		break;
	case ATTACK:
		FlyAttack(dt);
		break;
	default:
		break;
	}	
}

void Bat::Draw()
{
	ID3D11ShaderResourceView* texture = EnemyGetTexture();
	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &texture);

	XMFLOAT2 scale = GetScale();

	scale.x *= -(GetDirection());
	scale.y *= -1.0;

	SetColor(XMFLOAT4(1.0f, 0.0f, 1.0f, 1.0f));


	DrawSpriteEx(
		GetPos(),
		scale,
		GetColor(),
		m_animFrame + 6,
		4,
		4);
}

void Bat::StartAttack(const XMFLOAT2& playerPos, float dt)
{
	XMFLOAT2 pos = GetPos();

	m_targetY =playerPos.y;
	SetDirection(playerPos.x >= pos.x ? 1.0f : -1.0f);
	
	m_waveTime = 0.0f;

	pos.y -= m_dropSpeed * dt;
	pos.x += m_direction * 0.05f;
	if (pos.y <= m_targetY)
	{
		pos.y = m_targetY;
		m_waveMid = pos.y+m_waveSize;

		SetState(ATTACK);
	}
	SetPos(pos);
}

void Bat::FlyAttack(float dt)
{
	XMFLOAT2 pos = GetPos();
	pos.x += m_flySpeed * m_direction * dt;
	m_waveTime += dt;

	float wave = sinf(m_waveTime * m_waveFrq * 6.2831853f) * m_waveSize;
	pos.y = m_waveMid + wave;
	SetPos(pos);

	if (IsOutsideScreen())
	{
		RequestDelete();
		return;
	}

}

bool Bat::IsOutsideScreen() const
{
	float left, right, bottom, top;

	Camera2D_GetViewRect(&left, &right, &bottom, &top);

	XMFLOAT2 pos = GetPos();

	float margin = 2.0f;

	if (m_direction > 0.0f)
	{
		return pos.x > right + margin;
	}
	else
	{
		return pos.x < left - margin;
	}

}