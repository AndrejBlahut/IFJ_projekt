def testOdsazeni(a: Int, b: Double): Unit =
    var vysledek = a + b
    // Tento radek je komentar a nemel by zmenit odsazeni
    if vysledek >= a then
        vysledek = vysledek - a
    else
        vysledek = ()

    while vysledek != a do
        vysledek = vysledek + a

@main def run(): Unit =
    testOdsazeni(a, b)
