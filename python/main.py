import os
import datetime
import numpy as np
import tensorflow as tf
import keras
import SpaceShooter_IA

from model import (
    make_model,
    output_data_from_actions,
    NUM_MOVE_ACTIONS,
    NUM_SHOOT_ACTIONS,
    NUM_PARAMETERS,
)

# Configuration GPU
gpus = tf.config.list_physical_devices("GPU")
for gpu in gpus:
    try:
        tf.config.experimental.set_memory_growth(gpu, True)
    except RuntimeError as e:
        print(e)

MODEL_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "ai_model.keras")
FPS_REF = 60.0  # Référence du jeu normal (Game::Run)

# Hyperparamètres
GAMMA = 0.99
TAU = 0.005
LEARNING_RATE = 0.00025
EPSILON = 1.0
EPSILON_MIN = 0.1
EPSILON_MAX = 1.0
EPSILON_INTERVAL = EPSILON_MAX - EPSILON_MIN
EPSILON_RANDOM_FRAMES = 20_000
EPSILON_GREEDY_FRAMES = 230_000

BATCH_SIZE = 256
MAX_MEMORY_LENGTH = 1_000_000
MAX_STEPS_PER_EPISODE = 10_000
MAX_EPISODES = 500_000
UPDATE_AFTER_ACTIONS = 4
LOG_INTERVAL = 5_000

# Initialisation des réseaux
model = make_model()
model_target = make_model()

if os.path.isfile(MODEL_PATH):
    print("Loading model from", MODEL_PATH)
    model.load_weights(MODEL_PATH)
    model_target.load_weights(MODEL_PATH)
else:
    print("No existing model found, starting from scratch.")

model.summary()

optimizer = keras.optimizers.Adam(learning_rate=LEARNING_RATE, clipnorm=1.0)
loss_function = keras.losses.Huber()

# Replay Buffer pré-alloué
state_history = np.zeros((MAX_MEMORY_LENGTH, NUM_PARAMETERS), dtype=np.float32)
state_next_history = np.zeros((MAX_MEMORY_LENGTH, NUM_PARAMETERS), dtype=np.float32)
move_action_history = np.zeros(MAX_MEMORY_LENGTH, dtype=np.int32)
shoot_action_history = np.zeros(MAX_MEMORY_LENGTH, dtype=np.int32)
move_rewards_history = np.zeros(MAX_MEMORY_LENGTH, dtype=np.float32)
shoot_rewards_history = np.zeros(MAX_MEMORY_LENGTH, dtype=np.float32)
done_history = np.zeros(MAX_MEMORY_LENGTH, dtype=np.float32)

# TensorBoard
current_time = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
summary_writer = tf.summary.create_file_writer(f"logs/spaceshooter/{current_time}")


@tf.function
def train_step(
    state_sample,
    state_next_sample,
    move_reward_sample,
    shoot_reward_sample,
    move_action_sample,
    safe_shoot_actions,
    shoot_weights,
    done_sample,
):
    # Double DQN pour la branche mouvement
    online_next_move_q, _ = model(state_next_sample, training=False)
    next_move_masks = keras.ops.one_hot(
        keras.ops.argmax(online_next_move_q, axis=1), NUM_MOVE_ACTIONS
    )
    target_next_move_q, _ = model_target(state_next_sample, training=False)
    max_next_move_q = keras.ops.sum(target_next_move_q * next_move_masks, axis=1)

    target_move_q = move_reward_sample + (1.0 - done_sample) * GAMMA * max_next_move_q
    # Horizon immédiat (gamma=0) pour la branche tir
    target_shoot_q = shoot_reward_sample

    move_masks = keras.ops.one_hot(move_action_sample, NUM_MOVE_ACTIONS)
    shoot_masks = keras.ops.one_hot(safe_shoot_actions, NUM_SHOOT_ACTIONS)

    with tf.GradientTape() as tape:
        all_move_q, all_shoot_q = model(state_sample, training=True)
        predicted_move_q = keras.ops.sum(all_move_q * move_masks, axis=1)
        predicted_shoot_q = keras.ops.sum(all_shoot_q * shoot_masks, axis=1)

        move_loss = loss_function(target_move_q, predicted_move_q)
        shoot_loss = loss_function(target_shoot_q, predicted_shoot_q, sample_weight=shoot_weights)
        loss = move_loss + shoot_loss

    grads = tape.gradient(loss, model.trainable_variables)
    optimizer.apply_gradients(zip(grads, model.trainable_variables))

    # Mise à jour douce (Polyak averaging) du réseau cible
    for target_var, var in zip(model_target.trainable_variables, model.trainable_variables):
        target_var.assign(TAU * var + (1.0 - TAU) * target_var)

    return loss, move_loss, shoot_loss


@tf.function
def select_actions(state_tensor):
    move_q, shoot_q = model(state_tensor, training=False)
    return tf.argmax(move_q[0]), tf.argmax(shoot_q[0])


def main():
    env = SpaceShooter_IA.Game()
    env.showaiplay(False)

    epsilon = EPSILON
    buffer_counter = 0
    episode_count = 0
    frame_count = 0

    episode_reward_history = []
    episode_score_history = []
    running_reward = 0.0
    running_game_score = 0.0

    while episode_count < MAX_EPISODES:
        step_inputs = env.reset()
        state = np.array(step_inputs.obs, dtype=np.float32)
        episode_reward = 0.0
        final_game_score = 0
        final_ticks = 0

        if episode_count % 50 == 0:
            os.makedirs(os.path.dirname(MODEL_PATH), exist_ok=True)
            model.save(MODEL_PATH)

        for _ in range(MAX_STEPS_PER_EPISODE):
            frame_count += 1
            can_shoot = state[-1] > 0.5

            if frame_count < EPSILON_RANDOM_FRAMES or epsilon > np.random.rand():
                move_action = np.random.choice(NUM_MOVE_ACTIONS)
                shoot_action = np.random.choice(NUM_SHOOT_ACTIONS) if can_shoot else 0
            else:
                state_tensor = tf.expand_dims(tf.convert_to_tensor(state, dtype=tf.float32), 0)
                move_act, shoot_act = select_actions(state_tensor)
                move_action = int(move_act.numpy())
                shoot_action = int(shoot_act.numpy()) if can_shoot else 0


            if frame_count > EPSILON_RANDOM_FRAMES:
                epsilon = max(epsilon - EPSILON_INTERVAL / EPSILON_GREEDY_FRAMES, EPSILON_MIN)

            step_inputs = env.step(output_data_from_actions(move_action, shoot_action))
            state_next = np.array(step_inputs.obs, dtype=np.float32)
            done = step_inputs.done
            final_game_score = step_inputs.score
            final_ticks = step_inputs.ticks

            episode_reward += step_inputs.shoot_reward + step_inputs.move_reward

            idx = buffer_counter % MAX_MEMORY_LENGTH
            state_history[idx] = state
            state_next_history[idx] = state_next
            move_action_history[idx] = move_action
            shoot_action_history[idx] = shoot_action if can_shoot else -1
            move_rewards_history[idx] = step_inputs.move_reward
            shoot_rewards_history[idx] = step_inputs.shoot_reward
            done_history[idx] = float(done)
            buffer_counter += 1
            state = state_next

            current_buffer_size = min(buffer_counter, MAX_MEMORY_LENGTH)
            if frame_count % UPDATE_AFTER_ACTIONS == 0 and current_buffer_size > BATCH_SIZE:
                indices = np.random.choice(current_buffer_size, size=BATCH_SIZE)

                raw_shoot = shoot_action_history[indices]
                shoot_mask_valid = (raw_shoot != -1).astype(np.float32)
                valid_count = np.sum(shoot_mask_valid)
                normalized_shoot_weights = shoot_mask_valid * (BATCH_SIZE / (valid_count + 1e-8))
                safe_shoot_actions = np.where(raw_shoot != -1, raw_shoot, 0)

                loss, move_loss, shoot_loss = train_step(
                    state_history[indices],
                    state_next_history[indices],
                    move_rewards_history[indices],
                    shoot_rewards_history[indices],
                    move_action_history[indices],
                    safe_shoot_actions,
                    normalized_shoot_weights,
                    done_history[indices],
                )

                if frame_count % 100 == 0:
                    with summary_writer.as_default():
                        tf.summary.scalar("Loss/Total", loss, step=frame_count)
                        tf.summary.scalar("Loss/Move", move_loss, step=frame_count)
                        tf.summary.scalar("Loss/Shoot", shoot_loss, step=frame_count)
                        tf.summary.scalar("Metrics/Epsilon", epsilon, step=frame_count)

            if frame_count % LOG_INTERVAL == 0:
                print(
                    f"Episode {episode_count} | Frame {frame_count} | "
                    f"Running Reward: {running_reward:.2f} | "
                    f"Running Game Score: {running_game_score:.1f}"
                )

            if done:
                break

        episode_reward_history.append(episode_reward)
        episode_score_history.append(final_game_score)
        if len(episode_reward_history) > 100:
            episode_reward_history.pop(0)
            episode_score_history.pop(0)

        running_reward = float(np.mean(episode_reward_history))
        running_game_score = float(np.mean(episode_score_history))

        with summary_writer.as_default():
            tf.summary.scalar("Reward/Episode", episode_reward, step=episode_count)
            tf.summary.scalar("Reward/Running_100", running_reward, step=episode_count)
            tf.summary.scalar("Game/Score", final_game_score, step=episode_count)
            tf.summary.scalar("Game/Running_Score_100", running_game_score, step=episode_count)
            tf.summary.scalar("Game/Survival_Seconds", final_ticks / FPS_REF, step=episode_count)

        episode_count += 1

        if running_reward > 5000:
            print(f"Solved at episode {episode_count}!")
            model.save(MODEL_PATH)
            break


if __name__ == "__main__":
    main()
