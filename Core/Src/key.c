#include "key.h"

/* 每个按键的消抖状态和事件状态（文件作用域静态数组） */
static KeyDebounceState_t key_debounce_states[KEY_COUNT];
static KeyEventState_t    key_event_states[KEY_COUNT];

/**
 * @brief  读取按键的稳定状态（已消抖）
 * @param  key  按键标识
 * @retval true: 按下  false: 释放
 */
bool Key_ReadStable(KeyName_t key)
{
    KeyDebounceState_t *state = &key_debounce_states[key];
    bool raw = false;

    switch (key)
    {
    case KEY_1:
        raw = (KEY1_ReadPIN() == GPIO_PIN_SET);
        break;
    case KEY_2:
        raw = (KEY2_ReadPIN() == GPIO_PIN_SET);
        break;
    default:
        break;
    }

    if (raw != state->last_raw)
    {
        /* 电平跳变：重置计时，暂不更新 stable */
        state->last_tick = sysTickUptime;
        state->last_raw  = raw;
    }
    else if ((sysTickUptime - state->last_tick) >= DEBOUNCE_STABLE_MS)
    {
        /* 电平连续稳定超过消抖阈值 → 确认稳定状态 */
        state->stable = raw;
    }

    return state->stable;
}

/**
 * @brief  获取按键事件（单击 / 双击 / 长按）
 * @param  key  按键标识
 * @retval KeyEvent 枚举值
 * @note   每次轮询必须调用，以驱动内部状态机
 */
KeyEvent Key_GetEvent(KeyName_t key)
{
    KeyEventState_t *state = &key_event_states[key];
    bool pressed = Key_ReadStable(key);
    KeyEvent event = EVENT_NONE;

    switch (state->key_state)
    {
    case KEY_STATE_IDLE:
        if (pressed)
        {
            state->key_state      = KEY_STATE_PRESS;
            state->press_time     = sysTickUptime;
            state->long_triggered = false;
        }
        break;

    case KEY_STATE_PRESS:
        if (!pressed)
        {
            /* 释放 */
            if (!state->long_triggered)
            {
                /* 未触发长按 → 进入双击等待窗口 */
                state->key_state   = KEY_STATE_DOUBLE_WAIT;
                state->release_time = sysTickUptime;
            }
            else
            {
                /* 长按已触发，本次释放结束 */
                state->key_state = KEY_STATE_IDLE;
            }
        }
        else
        {
            /* 仍在按下，检查是否达到长按阈值 */
            if (!state->long_triggered &&
                (sysTickUptime - state->press_time >= LONG_PRESS_MS))
            {
                event             = EVENT_LONG_PRESS;
                state->long_triggered = true;
                state->key_state  = KEY_STATE_WAIT_RELEASE;
            }
        }
        break;

    case KEY_STATE_DOUBLE_WAIT:
        if (pressed)
        {
            /* 第二次按下 */
            state->key_state      = KEY_STATE_DOUBLE_PRESS;
            state->press_time     = sysTickUptime;
            state->long_triggered = false;
        }
        else if ((sysTickUptime - state->release_time) > DOUBLE_CLICK_GAP)
        {
            /* 超时未再次按下 → 判定为单击 */
            event            = EVENT_CLICK;
            state->key_state = KEY_STATE_IDLE;
        }
        break;

    case KEY_STATE_DOUBLE_PRESS:
        if (!pressed)
        {
            /* 第二次释放 */
            event = state->long_triggered ? EVENT_LONG_PRESS : EVENT_DOUBLE_CLICK;
            state->key_state = KEY_STATE_IDLE;
        }
        else
        {
            /* 第二次按下中，检查是否变为长按 */
            if (!state->long_triggered &&
                (sysTickUptime - state->press_time >= LONG_PRESS_MS))
            {
                event             = EVENT_LONG_PRESS;
                state->long_triggered = true;
                state->key_state  = KEY_STATE_WAIT_RELEASE;
            }
        }
        break;

    case KEY_STATE_WAIT_RELEASE:
        if (!pressed)
        {
            state->key_state = KEY_STATE_IDLE;
        }
        break;

    default:
        state->key_state = KEY_STATE_IDLE;
        break;
    }

    return event;
}
