#pragma once

#include <windows.h>
#include <cmath>
#include <cstdio> // sprintf_s

#include "framework.h"
#include "sprite.h"
#include "Input.h"

// Your headers
#include "StageManager.h"
#include "Leaderboard.h"
#include "HoopController.h"
// BallSystem removed (not needed anymore)

static inline float G_Clamp(float v, float a, float b)
{
    return (v < a) ? a : (v > b) ? b : v;
}

struct Game
{
    float W = 1280.0f;
    float H = 720.0f;

    StageManager stage;
    Leaderboard lb;
    HoopController hoopCtrl;

    sprite* playerBall = nullptr;   // the ball you aim & shoot
    sprite* hoopSpr = nullptr;   // the basket
    sprite* fontSprite = nullptr;   // font for text (only used via textout)

    float playerX = 0.0f;
    float playerY = 0.0f;
    float ballVx = 0.0f;
    float ballVy = 0.0f;

    float throwPower = 0.0f;
    bool isCharging = false;

    float ballDrawSize = 280.0f;
    float hoopDrawSize = 240.0f;

    bool showScorePopup = false;
    float popupTimer = 0.0f;


    int score = 0;

    const char* lbPath = "leaderboard.txt";

    inline void Init(framework& eng, sprite* playerBallSprite, sprite* hoopSprite, sprite* fontSpritePtr, const wchar_t* ballTex)
    {
        playerBall = playerBallSprite;
        hoopSpr = hoopSprite;
        fontSprite = fontSpritePtr;

        if (playerBall)
        {
            playerX = W / 2.0f - ballDrawSize / 2.0f;
            playerY = H - 140.0f;
            playerBall->movex = playerX;
            playerBall->movey = playerY;
            playerBall->visible = true;
        }

        if (hoopSpr)
        {
            hoopSpr->movex = W / 2.0f - hoopDrawSize / 2.0f;
            hoopSpr->movey = 100.0f;
            hoopSpr->visible = true;
        }

        hoopCtrl.SetHoop(hoopSpr);

        lb.Load(lbPath);
        Reset();
    }

    inline void Reset()
    {
        score = 0;
        isCharging = false;
        throwPower = 0.0f;
        ballVx = 0.0f;
        ballVy = 0.0f;

        stage.stage = 1;
        hoopCtrl.Reset();

        if (playerBall)
        {
            playerX = W / 2.0f - ballDrawSize / 2.0f;
            playerY = H - 140.0f;
            playerBall->movex = playerX;
            playerBall->movey = playerY;
            playerBall->visible = true;
        }
    }

    inline void Update(float dt, Input& input, framework& eng)
    {
        if (input.Pressed('R')) Reset();

        stage.UpdateFromScore(score);

        // Aiming (only when ball is at rest)
        if (playerBall && ballVx == 0.0f && ballVy == 0.0f)
        {
            if (input.Down(Input::PAD_LEFT))  playerX -= 300.0f * dt;
            if (input.Down(Input::PAD_RIGHT)) playerX += 300.0f * dt;

            playerX = G_Clamp(playerX, W / 2.0f - 220.0f, W / 2.0f + 220.0f);

            playerBall->movex = playerX;
            playerBall->movey = playerY;
        }

        // Charging & shooting
        bool chargingInput = input.Down(Input::PAD_TRG1);

        if (chargingInput)
        {
            isCharging = true;
            throwPower += dt * 1.5f;
            throwPower = G_Clamp(throwPower, 0.0f, 1.2f);
        }
        else if (isCharging)
        {
            isCharging = false;

            float power = G_Clamp(throwPower, 0.2f, 1.0f);

            float centerX = W / 2.0f;
            float aimOffset = (playerX + ballDrawSize / 2.0f - centerX) / 220.0f;

            ballVx = 500.0f * aimOffset * power;
            ballVy = -(900.0f + 1400.0f * power);

            throwPower = 0.0f;
        }

        // Ball flight
        if (ballVx != 0.0f || ballVy != 0.0f)
        {
            playerX += ballVx * dt;
            playerY += ballVy * dt;
            ballVy += 600.0f * dt;  // gravity

            if (playerBall)
            {
                playerBall->movex = playerX;
                playerBall->movey = playerY;
            }

            // Scoring
            if (hoopSpr)
            {
                float hoopCX = hoopSpr->movex + hoopDrawSize / 2.0f;
                float hoopCY = hoopSpr->movey + hoopDrawSize / 2.0f;
                float ballCX = playerX + ballDrawSize / 2.0f;
                float ballCY = playerY + ballDrawSize / 2.0f;

                float dx = ballCX - hoopCX;
                float dy = ballCY - hoopCY;
                float dist = std::sqrt(dx * dx + dy * dy);

                float triggerR = 90.0f;

                if (dist < triggerR && ballVy > 0.0f)
                {
                    score += 2;

                    showScorePopup = true;
                    popupTimer = 1.2f;   // show 1.2 seconds

                    ResetBallPosition();
                }

            }

            if (showScorePopup)
            {
                popupTimer -= dt;
                if (popupTimer <= 0.0f)
                {
                    showScorePopup = false;
                }
            }


            // Off-screen reset
            if (playerY > H + 200.0f || playerX < -200.0f || playerX > W + 200.0f)
            {
                ResetBallPosition();
            }
        }

        // Charging pulse
        if (playerBall)
        {
            if (isCharging)
            {
                float pulse = 1.0f + 0.15f * sinf(GetTickCount() * 0.02f);
                playerBall->r = pulse;
                playerBall->g = pulse;
                playerBall->b = 1.0f;
            }
            else
            {
                playerBall->r = playerBall->g = playerBall->b = 1.0f;
            }
        }

        lb.Submit(stage.stage, score);
        lb.Save(lbPath);
    }

    inline void ResetBallPosition()
    {
        playerX = W / 2.0f - ballDrawSize / 2.0f;
        playerY = H - 140.0f;
        ballVx = 0.0f;
        ballVy = 0.0f;

        if (playerBall)
        {
            playerBall->movex = playerX;
            playerBall->movey = playerY;
        }
    }

    inline void RenderCustom(framework& eng, ID3D11DeviceContext* ctx)
    {
        if (!ctx) return;

        // Draw player ball
        if (playerBall && playerBall->visible)
        {
            playerBall->render(ctx,
                playerBall->movex, playerBall->movey,
                ballDrawSize, ballDrawSize,
                playerBall->r, playerBall->g, playerBall->b, playerBall->a,
                playerBall->angel,
                0, 0, 0, 0);
        }

        // Draw hoop
        if (hoopSpr && hoopSpr->visible)
        {
            hoopSpr->render(ctx,
                hoopSpr->movex, hoopSpr->movey,
                hoopDrawSize, hoopDrawSize,
                hoopSpr->r, hoopSpr->g, hoopSpr->b, hoopSpr->a,
                hoopSpr->angel,
                0, 0, 0, 0);
        }

        // Always draw score in top-right corner
        if (fontSprite)
        {
            char scoreText[64];
            sprintf_s(scoreText, "SCORE : %d", score);

            float textX = W - 350.0f;   // from right edge (adjust if text overflows)
            float textY = 20.0f;        // from top

            fontSprite->textout(ctx,
                scoreText,
                textX, textY,
                48.0f, 48.0f,      // char size
                1.0f, 0.9f, 0.0f, 1.0f);  // yellow-orange
        }

        if (fontSprite && showScorePopup)
        {
            float centerX = W / 2.0f - 160.0f;
            float centerY = 220.0f;

            fontSprite->textout(ctx,
                "SCORE +2!",
                centerX, centerY,
                64.0f, 64.0f,
                1.0f, 1.0f, 0.0f, 1.0f);
        }

        // Debug overlay (only when enabled)
        if (eng.IsDebugDrawEnabled())
        {
            if (playerBall && hoopSpr && playerBall->visible && hoopSpr->visible)
            {
                float ballCX = playerBall->movex + ballDrawSize / 2.0f;
                float ballCY = playerBall->movey + ballDrawSize / 2.0f;
                float hoopCX = hoopSpr->movex + hoopDrawSize / 2.0f;
                float hoopCY = hoopSpr->movey + hoopDrawSize / 2.0f;

                eng.DrawDebugCircle(ballCX, ballCY,
                    ballDrawSize / 2.0f + 10.0f,
                    0.0f, 1.0f, 0.0f, 0.7f);

                float triggerR = 90.0f;
                eng.DrawDebugCircle(hoopCX, hoopCY, triggerR,
                    1.0f, 0.3f, 0.3f, 0.5f);

                eng.DrawDebugLine(ballCX, ballCY, hoopCX, hoopCY,
                    1.0f, 1.0f, 0.0f, 0.6f);

                float dx = ballCX - hoopCX;
                float dy = ballCY - hoopCY;
                float dist = std::sqrt(dx * dx + dy * dy);

                if (dist < triggerR + 30.0f)
                {
                    // Use fontSprite for trigger text (no purple sheet)
                    if (fontSprite)
                    {
                        fontSprite->textout(ctx,
                            "TRIGGER ACTIVE - SCORE +1",
                            hoopCX - 140.0f, hoopCY - 160.0f,
                            48.0f, 48.0f,
                            1.0f, 1.0f, 0.0f, 1.0f);
                    }
                }
            }
        }
    }
};