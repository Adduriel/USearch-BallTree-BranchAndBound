import os
import numpy as np
import h5py

ORIGEN = "datasets/glove-100-angular.hdf5"
DESTINO = "datasets/glove100"
BLOQUE = 10000

os.makedirs(DESTINO, exist_ok=True)


def convertir_vectores(dataset, ruta, nombre):
    cantidad, dimensiones = dataset.shape
    ceros = 0

    with open(ruta, "wb") as archivo:
        for inicio in range(0, cantidad, BLOQUE):
            fin = min(inicio + BLOQUE, cantidad)

            datos = np.asarray(dataset[inicio:fin], dtype=np.float32)

            if not np.all(np.isfinite(datos)):
                raise ValueError(f"{nombre}: hay valores no finitos")

            normas = np.linalg.norm(datos.astype(np.float64), axis=1)

            ceros += int(np.count_nonzero(normas == 0))

            if np.any(normas == 0):
                raise ValueError(
                    f"{nombre}: se encontraron vectores "
                    "de norma cero. No se puede aplicar "
                    "esta conversion sin revisar la metrica."
                )

            datos = (datos.astype(np.float64) / normas[:, None]).astype(np.float32)

            datos.tofile(archivo)

            print(f"{nombre}: {fin}/{cantidad}", flush=True)

    return ceros


with h5py.File(ORIGEN, "r") as h5:
    print("Claves:", list(h5.keys()))

    train = h5["train"]
    test = h5["test"]
    neighbors = h5["neighbors"]

    if train.ndim != 2 or test.ndim != 2:
        raise ValueError("Dimensiones de datos invalidas")

    n, d = train.shape
    q, dt = test.shape

    if d != dt:
        raise ValueError("Train y test tienen distintas dimensiones")

    if neighbors.ndim != 2 or neighbors.shape[0] != q:
        raise ValueError("Forma de referencias incorrecta")

    k_oficial = neighbors.shape[1]

    print("Entrenamiento:", train.shape)
    print("Consultas:", test.shape)
    print("Referencias:", neighbors.shape)

    ceros_train = convertir_vectores(train, f"{DESTINO}/train.bin", "TRAIN")

    ceros_test = convertir_vectores(test, f"{DESTINO}/test.bin", "TEST")

    with open(f"{DESTINO}/neighbors.bin", "wb") as archivo:
        for inicio in range(0, q, BLOQUE):
            fin = min(inicio + BLOQUE, q)

            ids = np.asarray(neighbors[inicio:fin], dtype=np.int64)

            if np.any(ids < 0) or np.any(ids >= n):
                raise ValueError("Referencias oficiales fuera de rango")

            ids.astype(np.int32).tofile(archivo)

    with open(f"{DESTINO}/metadata.txt", "w") as archivo:
        archivo.write(f"{n}\n")
        archivo.write(f"{q}\n")
        archivo.write(f"{d}\n")
        archivo.write(f"{k_oficial}\n")

    with open(f"{DESTINO}/metric.txt", "w") as archivo:
        archivo.write("angular_normalized_l2\n")

    print("\n=== CONVERSION TERMINADA ===")
    print("Vectores:", n)
    print("Dimensiones:", d)
    print("Consultas:", q)
    print("Vecinos oficiales:", k_oficial)
    print("Normas cero train:", ceros_train)
    print("Normas cero test:", ceros_test)
    print("Carpeta:", DESTINO)
