import argparse
from pathlib import Path
import h5py
import numpy as np


def export_vectors(dataset, path, angular, batch=10000):
    count, dims = dataset.shape
    with path.open("wb") as f:
        for start in range(0, count, batch):
            stop = min(start + batch, count)
            data = np.asarray(dataset[start:stop], dtype=np.float32)
            if not np.all(np.isfinite(data)):
                raise ValueError(f"{dataset.name}: NaN/Inf en fila {start}")
            if angular:
                norms = np.linalg.norm(data.astype(np.float64), axis=1)
                if np.any(norms == 0):
                    raise ValueError(f"{dataset.name}: norma cero; revisar metrica")
                data = (data.astype(np.float64) / norms[:, None]).astype(np.float32)
            data.tofile(f)
            print(f"{dataset.name}: {stop}/{count}", flush=True)


def main():
    parser = argparse.ArgumentParser(description="Convierte ANN-Benchmarks HDF5 denso a bins")
    parser.add_argument("nombre", help="Nombre de carpeta, p. ej. glove100")
    parser.add_argument("hdf5", help="Ruta del archivo HDF5")
    parser.add_argument("metrica", choices=["euclidean", "angular"])
    args = parser.parse_args()
    if "/" in args.nombre or "\\" in args.nombre or args.nombre in (".", ".."):
        parser.error("Nombre debe ser una sola carpeta")

    source = Path(args.hdf5)
    target = Path("datasets") / args.nombre
    target.mkdir(parents=True, exist_ok=True)
    angular = args.metrica == "angular"

    with h5py.File(source, "r") as h5:
        train, test, neighbors = (h5[x] for x in ("train", "test", "neighbors"))
        if train.ndim != 2 or test.ndim != 2 or neighbors.ndim != 2:
            raise ValueError("Los tres arrays deben ser matrices 2D densas")
        n, d = train.shape
        q, dt = test.shape
        if d != dt or neighbors.shape[0] != q or neighbors.shape[1] < 10:
            raise ValueError("Dimensiones incompatibles o referencias <10")
        if n >= 2**31:
            raise ValueError("El benchmark usa IDs int32")
        print(f"{args.nombre}: train={n}x{d}, test={q}x{d}, gt={neighbors.shape}", flush=True)

        export_vectors(train, target / "train.bin", angular)
        export_vectors(test, target / "test.bin", angular)
        with (target / "neighbors.bin").open("wb") as f:
            for start in range(0, q, 10000):
                stop = min(start + 10000, q)
                refs = np.asarray(neighbors[start:stop], dtype=np.int64)
                if np.any(refs < 0) or np.any(refs >= n):
                    raise ValueError("IDs fuera de rango")
                refs.astype(np.int32).tofile(f)
        (target / "metadata.txt").write_text(f"{n}\n{q}\n{d}\n{neighbors.shape[1]}\n", encoding="utf-8")
        (target / "metric.txt").write_text("angular_normalized_l2\n" if angular else "euclidean\n", encoding="utf-8")
    print(f"Listo: {target}", flush=True)


if __name__ == "__main__":
    main()
