import h5py
import numpy as np
from pathlib import Path

archivo = Path("datasets/sift-128-euclidean.hdf5")
salida = Path("datasets/sift128")
salida.mkdir(parents=True, exist_ok=True)

with h5py.File(archivo, "r") as f:
    print("Contenido:", list(f.keys()))

    for nombre in ["train", "test", "neighbors"]:
        if nombre not in f:
            raise ValueError(f"Falta {nombre}")

        print(nombre, f[nombre].shape, f[nombre].dtype)

    print("Metrica:", f.attrs.get("distance", "No indicada"))

    for nombre in ["train", "test"]:
        dataset = f[nombre]

        with open(salida / f"{nombre}.bin", "wb") as out:
            for inicio in range(0, dataset.shape[0], 10000):
                bloque = np.asarray(dataset[inicio : inicio + 10000], dtype="<f4")
                out.write(bloque.tobytes())

        print(f"Exportado: {nombre}.bin")

    vecinos = np.asarray(f["neighbors"], dtype="<i4")
    vecinos.tofile(salida / "neighbors.bin")

    with open(salida / "metadata.txt", "w") as out:
        out.write(f"{f['train'].shape[0]}\n")
        out.write(f"{f['test'].shape[0]}\n")
        out.write(f"{f['train'].shape[1]}\n")
        out.write(f"{f['neighbors'].shape[1]}\n")

print("Dataset preparado correctamente.")
