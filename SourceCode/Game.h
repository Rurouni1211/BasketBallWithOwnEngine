#pragma once

#include "framework.h"
#include "sprite.h"
#include "Input.h"
#include "StageManager.h"
#include "Leaderboard.h"
#include "HoopController.h"

#include <cmath>
#include <cstdio>
#include <windows.h>

struct Game
{
    static constexpr int SLOT_BACKGROUND = 0;
    static constexpr int SLOT_HOOP = 1;
    static constexpr int SLOT_BALL = 2;
    static constexpr int SLOT_AIM_LINE = 6;
    static constexpr int SLOT_FONT = 7;

    float W = 1280.0f;
    float H = 720.0f;

    StageManager stage;
    Leaderboard lb;
    HoopController hoopCtrl;

    sprite* background = nullptr;
    sprite* hoopSpr = nullptr;
    sprite* playerBall = nullptr;
    sprite* fontSprite = nullptr;

    float startBallX = 175.0f;
    float startBallY = 565.0f;
    float ballVx = 0.0f;
    float ballVy = 0.0f;
    float previousBallCenterY = 0.0f;

    float gravity = 980.0f;
    float aimDegrees = 40.0f;
    float throwPower = 0.0f;
    float chargeSpeed = 0.85f;

    bool isCharging = false;
    bool ballFlying = false;
    bool scoredThisThrow = false;

    bool showScorePopup = false;
    float popupTimer = 0.0f;

    int score = 0;
    const char* lbPath = "leaderboard.txt";

    inline void Init(framework& eng)
    {
        // Every graphic is retrieved from an ILTD-Engine property slot.
        background = eng.GetSprite(SLOT_BACKGROUND);
        hoopSpr = eng.GetSprite(SLOT_HOOP);
        playerBall = eng.GetSprite(SLOT_BALL);
        fontSprite = eng.GetSprite(SLOT_FONT);

        if (background)
        {
            background->movex = 0.0f;
            background->movey = 0.0f;
            background->width = W;
            background->height = H;
            background->visible = true;
        }

        if (hoopSpr)
        {
            hoopSpr->movex = 930.0f;
            hoopSpr->movey = 110.0f;
            hoopSpr->width = 185.0f;
            hoopSpr->height = 185.0f;
            hoopSpr->visible = true;
        }

        if (playerBall)
        {
            playerBall->width = 96.0f;
            playerBall->height = 96.0f;
            playerBall->visible = true;
        }

        if (fontSprite)
        {
            fontSprite->fontAtlas = true;
            fontSprite->visible = true;
        }

        hoopCtrl.SetHoop(hoopSpr);
        lb.Load(lbPath);
        Reset();
    }

    inline void Reset()
    {
        score = 0;
        stage.stage = 1;
        throwPower = 0.0f;
        isCharging = false;
        ballFlying = false;
        scoredThisThrow = false;
        showScorePopup = false;
        popupTimer = 0.0f;
        aimDegrees = 40.0f;

        hoopCtrl.Reset();
        ResetBallPosition();
    }

    inline void ResetBallPosition()
    {
        ballVx = 0.0f;
        ballVy = 0.0f;
        ballFlying = false;
        scoredThisThrow = false;
        throwPower = 0.0f;
        isCharging = false;

        if (playerBall)
        {
            playerBall->movex = startBallX;
            playerBall->movey = startBallY;
            playerBall->angel = 0.0f;
            playerBall->r = 1.0f;
            playerBall->g = 1.0f;
            playerBall->b = 1.0f;
            playerBall->a = 1.0f;
            playerBall->visible = true;
            previousBallCenterY = playerBall->movey + playerBall->height * 0.5f;
        }
    }

    inline void LaunchBall()
    {
        if (!playerBall || ballFlying) return;

        const float radians = aimDegrees * 3.1415926535f / 180.0f;
        const float speed = 900.0f + throwPower * 550.0f;

        ballVx = std::cos(radians) * speed;
        ballVy = -std::sin(radians) * speed;
        previousBallCenterY = playerBall->movey + playerBall->height * 0.5f;

        ballFlying = true;
        scoredThisThrow = false;
        isCharging = false;
    }

    inline void RegisterScore()
    {
        ++score;
        stage.UpdateFromScore(score);

        showScorePopup = true;
        popupTimer = 0.85f;
        scoredThisThrow = true;

        lb.Submit(stage.stage, score);
        lb.Save(lbPath);

        if (playerBall)
        {
            playerBall->r = 0.65f;
            playerBall->g = 1.0f;
            playerBall->b = 0.65f;
        }
    }

    inline void Update(float dt, Input& input, framework& eng)
    {
        // Refresh links in case a sprite was replaced from the engine Properties UI.
        background = eng.GetSprite(SLOT_BACKGROUND);
        hoopSpr = eng.GetSprite(SLOT_HOOP);
        playerBall = eng.GetSprite(SLOT_BALL);
        fontSprite = eng.GetSprite(SLOT_FONT);
        if (fontSprite) fontSprite->fontAtlas = true;
        hoopCtrl.hoop = hoopSpr;

        if (GetAsyncKeyState('R') & 1)
            Reset();

        if (!ballFlying)
        {
            if (input.Down(Input::PAD_LEFT))
                aimDegrees += 55.0f * dt;
            if (input.Down(Input::PAD_RIGHT))
                aimDegrees -= 55.0f * dt;

            if (aimDegrees < 28.0f) aimDegrees = 28.0f;
            if (aimDegrees > 78.0f) aimDegrees = 78.0f;

            if (input.Pressed(Input::PAD_TRG1))
            {
                isCharging = true;
                throwPower = 0.0f;
            }

            if (isCharging && input.Down(Input::PAD_TRG1))
            {
                throwPower += chargeSpeed * dt;
                if (throwPower > 1.0f) throwPower = 1.0f;
            }

            if (isCharging && input.Released(Input::PAD_TRG1))
                LaunchBall();
        }
        else if (playerBall)
        {
            const float previousY = previousBallCenterY;

            ballVy += gravity * dt;
            playerBall->movex += ballVx * dt;
            playerBall->movey += ballVy * dt;
            playerBall->angel += 4.0f * dt;

            const float ballCenterX = playerBall->movex + playerBall->width * 0.5f;
            const float ballCenterY = playerBall->movey + playerBall->height * 0.5f;
            previousBallCenterY = ballCenterY;

            if (hoopSpr && !scoredThisThrow && ballVy > 0.0f)
            {
                const float rimX = hoopSpr->movex + hoopSpr->width * 0.5f;
                const float rimY = hoopSpr->movey + hoopSpr->height * 0.46f;
                const float halfOpening = hoopSpr->width * 0.27f;

                const bool crossedRim = previousY <= rimY && ballCenterY > rimY;
                const bool insideOpening = std::fabs(ballCenterX - rimX) <= halfOpening;

                if (crossedRim && insideOpening)
                    RegisterScore();
            }

            const bool outLeft = playerBall->movex + playerBall->width < -100.0f;
            const bool outRight = playerBall->movex > W + 100.0f;
            const bool outBottom = playerBall->movey > H + 120.0f;
            const bool outTop = playerBall->movey + playerBall->height < -250.0f;

            if (outLeft || outRight || outBottom || outTop)
                ResetBallPosition();
        }

        stage.UpdateFromScore(score);
        hoopCtrl.Update(dt, stage.stage);

        if (showScorePopup)
        {
            popupTimer -= dt;
            if (popupTimer <= 0.0f)
                showScorePopup = false;
        }
    }

    inline void RenderHUD(framework& eng, ID3D11DeviceContext* ctx)
    {
        if (!ctx) return;

        if (!ballFlying && playerBall && playerBall->visible)
        {
            constexpr float PI = 3.1415926535f;

            const float radians =
                aimDegrees * PI / 180.0f;

            const float directionX = std::cos(radians);
            const float directionY = -std::sin(radians);

            const float ballCenterX =
                playerBall->movex + playerBall->width * 0.5f;

            const float ballCenterY =
                playerBall->movey + playerBall->height * 0.5f;

            // Begin at the edge of the basketball.
            const float startOffset =
                playerBall->width * 0.48f;

            const float startX =
                ballCenterX + directionX * startOffset;

            const float startY =
                ballCenterY + directionY * startOffset;

            // Line becomes slightly longer while charging.
            const float lineLength =
                240.0f + throwPower * 100.0f;

            const float endX =
                startX + directionX * lineLength;

            const float endY =
                startY + directionY * lineLength;

            eng.DrawDebugLine(
                startX,
                startY,
                endX,
                endY,
                1.0f,  // red
                0.9f,  // green
                0.1f,  // blue
                1.0f); // alpha
        }

        // Always use the font linked in engine property slot 7.
        fontSprite = eng.GetSprite(SLOT_FONT);
        if (!fontSprite || !fontSprite->visible) return;

        char text[96]{};

        sprintf_s(text, "SCORE %d", score);
        fontSprite->textout(ctx, text, 900.0f, 24.0f, 30.0f, 38.0f,
            1.0f, 0.88f, 0.15f, 1.0f);

        sprintf_s(text, "BEST %d", lb.bestScore);
        fontSprite->textout(ctx, text, 900.0f, 66.0f, 22.0f, 30.0f,
            1.0f, 1.0f, 1.0f, 1.0f);

        sprintf_s(text, "STAGE %d  BEST STAGE %d", stage.stage, lb.bestStage);
        fontSprite->textout(ctx, text, 32.0f, 24.0f, 20.0f, 28.0f,
            0.75f, 0.9f, 1.0f, 1.0f);

        sprintf_s(text, "A D AIM  SPACE THROW  R RESET");
        fontSprite->textout(ctx, text, 32.0f, 670.0f, 15.0f, 22.0f,
            1.0f, 1.0f, 1.0f, 0.9f);

        if (!ballFlying)
        {
            sprintf_s(text, "ANGLE %d  POWER %d%%",
                static_cast<int>(aimDegrees), static_cast<int>(throwPower * 100.0f));
            fontSprite->textout(ctx, text, 32.0f, 620.0f, 18.0f, 26.0f,
                0.9f, 0.95f, 1.0f, 1.0f);
        }

        if (showScorePopup)
        {
            fontSprite->textout(ctx, "SCORE +1!", 485.0f, 210.0f, 36.0f, 48.0f,
                1.0f, 1.0f, 0.15f, 1.0f);
        }
    }
};