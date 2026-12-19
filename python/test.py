import os
import argparse
import numpy as np
import tensorflow as tf
import keras
import SpaceShooter_IA

from model import (
    make_model,
    output_data_from_actions,
    NUM_MOVE_ACTIONS,
    NUM_SHOOT_ACTIONS,
)

FPS_REF = 60.0
DEFAULT_MODEL_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "best_ai_model.keras")

def evaluate(mode="model", model_path=DEFAULT_MODEL_PATH, episodes=30, render=False):
    gpus = tf.config.list_physical_devices("GPU")
    for gpu in gpus:
        try:
            tf.config.experimental.set_memory_growth(gpu, True)
        except RuntimeError as e:
            print(e)

    model = None
    if mode == "model":
        model = make_model()
        if not os.path.isfile(model_path):
            raise FileNotFoundError(f"Modèle introuvable : {model_path}")
        print(f"Chargement du modèle : {model_path}")
        model.load_weights(model_path)

    env = SpaceShooter_IA.Game()
    env.showaiplay(render)

    scores = []
    survival_times = []

    for ep in range(1, episodes + 1):
        step_inputs = env.reset()
        state = np.array(step_inputs.obs, dtype=np.float32)

        while True:
            can_shoot = state[-1] > 0.5

            if mode == "random":
                move_action = np.random.choice(NUM_MOVE_ACTIONS)
                shoot_action = np.random.choice(NUM_SHOOT_ACTIONS) if can_shoot else 0
            else:
                tensor = keras.ops.expand_dims(keras.ops.convert_to_tensor(state), 0)
                move_q, shoot_q = model(tensor, training=False)
                move_action = int(keras.ops.argmax(move_q[0]))
                shoot_action = int(keras.ops.argmax(shoot_q[0])) if can_shoot else 0

            step_inputs = env.step(output_data_from_actions(move_action, shoot_action))
            state = np.array(step_inputs.obs, dtype=np.float32)

            if step_inputs.done:
                score = step_inputs.score
                seconds = step_inputs.ticks / FPS_REF
                scores.append(score)
                survival_times.append(seconds)
                print(f"Épisode {ep:02d}/{episodes} | Score : {score:5d} | Survie : {seconds:6.2f}s")
                break

    print("\n--- Résumé de l'évaluation ---")
    print(f"Agent          : {mode}")
    print(f"Épisodes       : {episodes}")
    print(
        f"Score classique: moy={np.mean(scores):.1f} | std={np.std(scores):.1f} "
        f"| min={np.min(scores)} | max={np.max(scores)}"
    )
    print(
        f"Temps de survie: moy={np.mean(survival_times):.2f}s | std={np.std(survival_times):.2f}s "
        f"| min={np.min(survival_times):.2f}s | max={np.max(survival_times):.2f}s"
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Évaluation et démo de l'agent SpaceShooter")
    parser.add_argument("--mode", choices=["model", "random"], default="model")
    parser.add_argument("--model", default=DEFAULT_MODEL_PATH)
    parser.add_argument("--episodes", type=int, default=30)
    parser.add_argument("--render", action="store_true")
    args = parser.parse_args()

    evaluate(mode=args.mode, model_path=args.model, episodes=args.episodes, render=args.render)
