#include "fallingFloor.h"
#include "collision.h"
#include "direct3d.h"
#include "map.h"
#include "movingRock.h"
#include "player.h"
#include "chibi.h"
#include "sprite.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
// マップ上の1マス分の落下床の状態
struct FallingFloorState
{
    XMFLOAT2 pos{};
    XMFLOAT2 size{ TILE_SIZE, TILE_SIZE };
    float velocityY = 0.0f;
    bool activated = false;
};

std::vector<FallingFloorState> floors;
constexpr float FALLING_FLOOR_GRAVITY = 0.0025f;
constexpr float FALLING_FLOOR_MAX_SPEED = 0.1f;
constexpr float FALLING_FLOOR_EPSILON = 0.01f;
constexpr float FALLING_FLOOR_TRIGGER_CENTER_RATIO = 0.5f;

// プレイヤーが落下床の上辺中央に乗っているかを判定する
bool IsOnTopOf(const XMFLOAT2& riderPos, const XMFLOAT2& riderSize,
 const FallingFloorState& floor)
{
    const float floorTop = floor.pos.y + floor.size.y * 0.5f;
    const float riderBottom = riderPos.y - riderSize.y * 0.5f;
    const float triggerHalfWidth = floor.size.x * FALLING_FLOOR_TRIGGER_CENTER_RATIO * 0.5f;
    const float triggerLeft = floor.pos.x - triggerHalfWidth;
    const float triggerRight = floor.pos.x + triggerHalfWidth;
    const float riderLeft = riderPos.x - riderSize.x * 0.5f;
    const float riderRight = riderPos.x + riderSize.x * 0.5f;

    return riderBottom >= floorTop - 0.1f && riderBottom <= floorTop + 0.1f &&
        riderRight >= triggerLeft && riderLeft <= triggerRight;
}

// 横に隣接する落下床かを判定する
bool AreAdjacent(const FallingFloorState& left, const FallingFloorState& right)
{
    const float verticalDistance = std::abs(left.pos.y - right.pos.y);
    const float horizontalDistance = std::abs(left.pos.x - right.pos.x);
    const float requiredHorizontalDistance =
        (left.size.x + right.size.x) * 0.5f;

    return verticalDistance <= FALLING_FLOOR_EPSILON &&
        std::abs(horizontalDistance - requiredHorizontalDistance) <= FALLING_FLOOR_EPSILON;
}

// 落下中の床が切り離した体の上に着地したかを判定する
bool HitChibi(const FallingFloorState& floor, const XMFLOAT2& nextPos,
    XMFLOAT2& hitPos, XMFLOAT2& hitSize)
{
    Chibi* const* chibis = GetChibi();
    for (int i = 0; i < CHIBI_MAX; ++i)
    {
        if (chibis[i] == nullptr) continue;

        const XMFLOAT2 chibiPos = chibis[i]->GetPos();
        const XMFLOAT2 chibiSize = chibis[i]->GetScale();
        if (!CheckBoxCollider(nextPos, chibiPos, floor.size, chibiSize)) continue;

      const float previousFloorBottom = floor.pos.y - floor.size.y * 0.5f;
        const float floorBottom = nextPos.y - floor.size.y * 0.5f;
        const float chibiTop = chibiPos.y + chibiSize.y * 0.5f;
        if (previousFloorBottom >= chibiTop - FALLING_FLOOR_EPSILON &&
            floorBottom <= chibiTop + FALLING_FLOOR_EPSILON)
        {
            hitPos = chibiPos;
            hitSize = chibiSize;
            return true;
        }
    }

    return false;
}
}

void FallingFloorInitialize()
{
    floors.clear();

    // マップ上のFALLING_FLOORタイルを動的な落下床として登録する
    for (int y = 0; y < MapGetHeight(); ++y)
    {
        for (int x = 0; x < MapGetWidth(); ++x)
        {
            if (MapGetTile(x, y) != FALLING_FLOOR) continue;

            floors.push_back({ MapToWorld(x, y), { TILE_SIZE, TILE_SIZE }, 0.0f, false });
            MapSetTile(x, y, 0);
        }
    }
}

void FallingFloorFinalize()
{
    // 登録されている落下床をすべて削除する
    floors.clear();
}

void FallingFloorUpdate()
{
    Player* player = GetPlayer();
    if (player == nullptr) return;

    // プレイヤーまたは岩が上面中央に乗った床を落下開始状態にする
    // ??????郊?[?h????????????????落下床???S??????A?N?e?B?u?????B
    for (FallingFloorState& floor : floors)
    {
        if (floor.activated) continue;

        floor.activated = IsOnTopOf(player->GetPos(), player->GetSize(), floor) ||
            MovingRockIsOnTopOf(floor.pos, floor.size);
    }

    // 起動した床に隣接する床を同じ落下グループに追加する
    // ??????郊?[?h????A?????????隣??n?v?[??????????????A?N?e?B?u?????B
    bool activatedFloorAdded = true;
    while (activatedFloorAdded)
    {
        activatedFloorAdded = false;
        for (FallingFloorState& floor : floors)
        {
            if (floor.activated) continue;

            for (const FallingFloorState& other : floors)
            {
                if (!other.activated || !AreAdjacent(floor, other)) continue;

                floor.activated = true;
                activatedFloorAdded = true;
                break;
            }
        }
    }

    // 隣接床を1枚の板として、グループ単位で落下・着地処理する
    std::vector<bool> processed(floors.size(), false);
    for (size_t start = 0; start < floors.size(); ++start)
    {
        if (processed[start]) continue;

        std::vector<size_t> group;
        group.push_back(start);
        processed[start] = true;

        for (size_t i = 0; i < group.size(); ++i)
        {
            for (size_t j = 0; j < floors.size(); ++j)
            {
                if (processed[j] || !AreAdjacent(floors[group[i]], floors[j])) continue;

                processed[j] = true;
                group.push_back(j);
            }
        }

        bool groupActivated = false;
        for (size_t index : group)
        {
            if (floors[index].activated)
            {
                groupActivated = true;
                break;
            }
        }
        if (!groupActivated) continue;

        float velocityY = floors[group.front()].velocityY;
        velocityY = (std::max)(velocityY - FALLING_FLOOR_GRAVITY,
            -FALLING_FLOOR_MAX_SPEED);

        bool landed = false;
        float landingCorrection = 0.0f;
      // グループ内のどれか1マスでも地面または切り離した体に着地するか調べる
        for (size_t index : group)
        {
            FallingFloorState& floor = floors[index];
            const XMFLOAT2 nextPos{ floor.pos.x, floor.pos.y + velocityY };

            XMFLOAT2 hitPos{};
            XMFLOAT2 hitSize{};
            int hitTileID = 0;
            if (MapCheckTileCollision(nextPos, floor.size, hitPos, hitSize, hitTileID))
            {
                const float previousFloorBottom = floor.pos.y - floor.size.y * 0.5f;
                const float nextFloorBottom = nextPos.y - floor.size.y * 0.5f;
                const float hitTop = hitPos.y + hitSize.y * 0.5f;

                if (velocityY < 0.0f &&
                    previousFloorBottom >= hitTop - FALLING_FLOOR_EPSILON &&
                    nextFloorBottom <= hitTop + FALLING_FLOOR_EPSILON)
                {
                    landed = true;
                    landingCorrection = hitTop + floor.size.y * 0.5f - nextPos.y;
                    break;
                }
            }

            if (HitChibi(floor, nextPos, hitPos, hitSize))
            {
                landed = true;
                landingCorrection = hitPos.y + hitSize.y * 0.5f +
                    floor.size.y * 0.5f - nextPos.y;
                break;
            }
        }

        for (size_t index : group)
        {
            FallingFloorState& floor = floors[index];
         // 着地した場合は補正量を全マスに適用し、板全体を停止させる
            floor.pos.y += velocityY + (landed ? landingCorrection : 0.0f);
            floor.velocityY = landed ? 0.0f : velocityY;
        }
    }
}

void FallingFloorDraw(ID3D11ShaderResourceView* texture)
{
  // 落下中・停止中を含むすべての落下床を描画する
    Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &texture);
   for (const FallingFloorState& floor : floors)
    {
        DrawSpriteAq(floor.pos, floor.size, XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f }, STONE - 1, 4, 4);
    }
}

bool FallingFloorCheckCollision(const XMFLOAT2& pos, const XMFLOAT2& size,
    XMFLOAT2& hitPos, XMFLOAT2& hitSize)
{
    // プレイヤーや岩が落下床に乗れるよう、通常の衝突判定に使用する
   for (const FallingFloorState& floor : floors)
    {
        if (!CheckBoxCollider(pos, floor.pos, size, floor.size)) continue;
        hitPos = floor.pos;
        hitSize = floor.size;
        return true;
    }

    return false;
}
