import math
import SpaceShooter_IA
from keras import layers, Input, Model
from keras.layers import LeakyReLU

"""
Actions de mouvement (9) :
0: Ne pas bouger, 1: Haut, 2: Haut-Droite, 3: Droite, 4: Bas-Droite,
5: Bas, 6: Bas-Gauche, 7: Gauche, 8: Haut-Gauche

Actions de tir (9) :
0: Ne pas tirer, 1..8: Tir tous les 45 degrés (45° à 360°)
"""

NUM_MOVE_ACTIONS = 9
NUM_SHOOT_ACTIONS = 9
NUM_PARAMETERS = 54


def make_model():
    inputs = Input(shape=(NUM_PARAMETERS,))

    # Tronc commun
    x = layers.Dense(256)(inputs)
    x = LeakyReLU()(x)
    x = layers.Dense(256)(x)
    x = LeakyReLU()(x)
    x = layers.Dense(128)(x)
    x = LeakyReLU()(x)

    # Branche mouvement
    move = layers.Dense(128)(x)
    move = LeakyReLU()(move)
    move_output = layers.Dense(NUM_MOVE_ACTIONS, activation="linear", name="move_q")(move)

    # Branche tir
    shoot = layers.Dense(128)(x)
    shoot = LeakyReLU()(shoot)
    shoot_output = layers.Dense(NUM_SHOOT_ACTIONS, activation="linear", name="shoot_q")(shoot)

    return Model(inputs=inputs, outputs=[move_output, shoot_output])


def output_data_from_actions(move_action, shoot_action):
    output = SpaceShooter_IA.AIDataOutput()

    if move_action == 1:
        output.up = True
    elif move_action == 2:
        output.up = True
        output.right = True
    elif move_action == 3:
        output.right = True
    elif move_action == 4:
        output.down = True
        output.right = True
    elif move_action == 5:
        output.down = True
    elif move_action == 6:
        output.down = True
        output.left = True
    elif move_action == 7:
        output.left = True
    elif move_action == 8:
        output.up = True
        output.left = True

    if shoot_action != 0:
        output.shoot = True
        angle_rad = math.radians(shoot_action * 45.0) # 10 pour l'ancien modèle
        output.x = math.cos(angle_rad)
        output.y = math.sin(angle_rad)
    else:
        output.shoot = False
        output.x = 0.0
        output.y = 0.0

    return output